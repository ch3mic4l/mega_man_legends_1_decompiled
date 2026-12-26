#!/usr/bin/env python3
"""The build ground of the 2.0 Vulkan renderer (docs/design-2.0/renderer-plan.md, "Build ground"): the Vulkan headers and a
GLSL-to-SPIR-V compiler, pinned in tools/tools.lock (the entries with `"optional": "vk"`) and kept in a folder OUTSIDE
the checkout. Nothing of them is ever in git or in a gitignored folder of the tree (docs/legal.md).

    .venv/bin/python tools/pc/vk_sdk.py path                 print the folder (and nothing else)
    .venv/bin/python tools/pc/vk_sdk.py fetch [--archives DIR]   download (or take from DIR) and verify the pinned archives,
                                                             unpack the headers, the licences and the compiler's source
    .venv/bin/python tools/pc/vk_sdk.py build [-j N]         build the compiler from that source (CMake + Ninja, nice)
    .venv/bin/python tools/pc/vk_sdk.py check                0 when the folder is complete for this lock, else 3 and what is missing
    .venv/bin/python tools/pc/vk_sdk.py keep DIR             the complete folder's kept form in DIR/<name> (m7-gatevk20a): headers,
                                                             licences, the built compiler, sdk.json, the headers' pinned archive
                                                             and SHA256SUMS; <name> is `tools-vkkit-<key>`. Written once: an
                                                             existing DIR/<name> is checked and left. Prints the folder.
    .venv/bin/python tools/pc/vk_sdk.py restore KEPT         the folder from a kept kit instead of the download and the build, after
                                                             checking it (below); a refused kit changes nothing, exit 1
    .venv/bin/python tools/pc/vk_sdk.py kept-name            print `tools-vkkit-<key>` for this lock (and nothing else)
    .venv/bin/python tools/pc/vk_sdk.py swdriver [--archives DIR]   a software Vulkan driver for tests on a machine or job image
                                                             that has the loader but no driver: prints the driver file to name in
                                                             VK_ICD_FILENAMES / VK_DRIVER_FILES (and nothing else)

The folder: `$MML_VK_SDK` when set, else `${XDG_CACHE_HOME:-~/.cache}/mml1/vk-sdk/<key>`, <key> the first 16 hex digits of
the sha256 over the pinned entries (a new pin is a new folder; an old one is simply left). A folder inside the checkout is
refused, whatever names it. Layout:

    include/vulkan/*.h, include/vk_video/*.h   Khronos Vulkan-Headers (Apache-2.0 OR MIT): the only part the PC build compiles
                                               against. No loader library is needed to build: the renderer opens the system's
                                               Vulkan loader at run time (src/pc/gpu/vk/vk_device.c).
    licenses/Vulkan-Headers/, licenses/glslang/  the licence files as shipped in the archives (tools/pc/notices.py reads the first)
    src/glslang/                               the compiler's source; glslang-build/ its CMake tree
    bin/glslang                                the compiler (a build tool only: it is never shipped, only its SPIR-V output is)
    sdk.json                                   what was installed: the lock entries and the key (written last)
    swdriver/                                  `swdriver` only: Mesa's CPU driver (lavapipe, MIT), unpacked without root from the pinned
                                               Ubuntu 24.04 package (the entry with `"optional": "vk-test"`; it matches the Mesa of the
                                               MJS job image, tools/mjs/Containerfile, whose libraries it loads) and `lvp_icd.json`
                                               naming the unpacked library. A test tool: never linked, never shipped. A system with a
                                               Vulkan driver of its own (any GPU's, or the distribution's lavapipe) does not need it.

A kept kit (`keep`, `restore`; tools/pc/vk_compile.py and the gate's step use it so that a job neither downloads nor builds:
docs/mjs.md, "The kept Vulkan kit") is taken only when all of this holds, else it is refused with the reason: its sdk.json
carries this lock's key; SHA256SUMS lists exactly its files and every checksum fits; its copy of the headers' archive has
the sha256 tools/tools.lock pins and every header equals that archive's member (so the headers are the pinned ones, whoever
made the folder); the compiler starts (`glslang --version`: a kit built for another system's libraries is refused, not used).
The compiler is a build product, so no pin of the lock can name it: its checksum in SHA256SUMS guards the copy.

No root, no system package beyond what the SDL3 build already needs (CMake, Ninja, a C++ compiler). The same headers serve the
MinGW build (they are plain C headers; the Windows loader is `vulkan-1.dll`, opened at run time as well).

Exit 0; 2 on a usage or environment problem (no CMake, a folder inside the checkout, no network and no --archives); 3 when
`check` finds the folder incomplete; a failed download, checksum or build prints the reason and exits 1.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)

LOCK = ROOT / "tools/tools.lock"
GROUP = "vk"
TEST_GROUP = "vk-test"
SWDRIVER = "mesa-vulkan-drivers-deb"
HEADERS = "vulkan-headers"
GLSLANG = "glslang-src"
ENV = "MML_VK_SDK"

# glslang's CMake cache: the standalone compiler only, no optimizer (SPIRV-Tools is a separate download we do not need),
# no HLSL front end, no tests, static
GLSLANG_OPTIONS = {
    "CMAKE_BUILD_TYPE": "Release",
    "ENABLE_OPT": "OFF",
    "ENABLE_HLSL": "OFF",
    "GLSLANG_TESTS": "OFF",
    "BUILD_SHARED_LIBS": "OFF",
    "BUILD_EXTERNAL": "OFF",
    "ENABLE_GLSLANG_JS": "OFF",
    "ENABLE_PCH": "OFF",
}


class Problem(Exception):
    def __init__(self, text, code=1):
        super().__init__(text)
        self.code = code


def lock_entries(lock=LOCK, text=None):
    """The `vk` entries of tools/tools.lock by name; both must be there and pinned. TEXT: the lock's text instead of the file
    (a revision's lock: `git show REV:tools/tools.lock`)."""
    try:
        tools = {t["name"]: t for t in json.loads(Path(lock).read_text() if text is None else text)["tools"]
                 if t.get("optional") == GROUP}
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as e:
        raise Problem(f"tools/tools.lock cannot be read ({e})", 2)
    for name in (HEADERS, GLSLANG):
        if name not in tools:
            raise Problem(f"tools/tools.lock has no {name!r} entry with \"optional\": \"{GROUP}\"", 2)
        if len(tools[name].get("sha256", "")) != 64:
            raise Problem(f"tools/tools.lock: {name} is not pinned by sha256", 2)
    return tools


def sdk_key(entries):
    h = hashlib.sha256()
    for name in sorted(entries):
        h.update(f"{name}\0{entries[name]['url']}\0{entries[name]['sha256']}\n".encode())
    return h.hexdigest()[:16]


def inside(path, root):
    """True when `path` lies in the tree `root`, by its written form or resolved: a link out of the tree (a job clone's `bin`
    is one) does not make `bin/vk` an outside folder, and a link into the tree does not hide one."""
    for p, r in ((Path(os.path.abspath(path)), Path(os.path.abspath(root))), (Path(path).resolve(), Path(root).resolve())):
        if p == r or r in p.parents:
            return True
    return False


def sdk_dir(entries, env=None, root=ROOT):
    """The folder, never inside the checkout `root` (resolved: a symbolic link into the tree is refused too)."""
    env = os.environ if env is None else env
    if env.get(ENV):
        dest = Path(env[ENV]).expanduser()
        if not dest.is_absolute():
            raise Problem(f"{ENV} must be an absolute path: {env[ENV]}", 2)
    else:
        cache = Path(env.get("XDG_CACHE_HOME") or Path(env.get("HOME", "~")).expanduser() / ".cache")
        dest = cache / "mml1" / "vk-sdk" / sdk_key(entries)
    if inside(dest, root):
        raise Problem(f"the Vulkan build folder must be outside the checkout ({root}): {dest}\n"
                      f"vendor kits never sit in the tree, tracked or ignored (docs/legal.md); set {ENV} elsewhere", 2)
    return dest


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def archive_name(entry):
    suffix = ".tar.gz" if entry["url"].endswith(".tar.gz") else Path(entry["url"]).suffix
    return f"{entry['name']}-{entry['sha256'][:16]}{suffix}"


def obtain(entry, dest, archives=None):
    """The verified archive of `entry`: from `archives` (a folder of already downloaded files, by this tool's own file
    name or the URL's last part) or downloaded into <dest>/archives."""
    name = archive_name(entry)
    candidates = []
    if archives is not None:
        candidates += [Path(archives) / name, Path(archives) / entry["url"].rsplit("/", 1)[1]]
    store = dest / "archives"
    candidates.append(store / name)
    for c in candidates:
        if c.is_file() and sha256_of(c) == entry["sha256"]:
            return c
    if archives is not None:
        raise Problem(f"{entry['name']}: no file in {archives} has sha256 {entry['sha256']} (looked for {name})")
    store.mkdir(parents=True, exist_ok=True)
    tmp = store / (name + ".part")
    # stderr: `swdriver` and `path` print one path on stdout for a caller's $(...) (a first run downloads)
    print(f"vk_sdk: downloading {entry['url']}", file=sys.stderr)
    try:
        with urllib.request.urlopen(entry["url"], timeout=120) as r, open(tmp, "wb") as f:
            shutil.copyfileobj(r, f)
    except OSError as e:
        tmp.unlink(missing_ok=True)
        raise Problem(f"{entry['name']}: download failed ({e}); with no network, download the archive elsewhere and "
                      f"pass its folder as --archives", 2)
    got = sha256_of(tmp)
    if got != entry["sha256"]:
        tmp.unlink()
        raise Problem(f"{entry['name']}: sha256 {got}, tools/tools.lock says {entry['sha256']}")
    tmp.replace(store / name)
    return store / name


def unpack(archive, dest, keep):
    """Extracts the members of `archive` below its one top folder for which keep(relative path) is true into `dest`
    (plain files and folders only; no link, no path that leaves `dest`)."""
    dest = Path(dest)
    with tarfile.open(archive) as tar:
        for m in tar:
            parts = Path(m.name).parts
            if len(parts) < 2 or ".." in parts or m.name.startswith("/"):
                continue
            rel = Path(*parts[1:])
            if not keep(rel.as_posix()):
                continue
            target = dest / rel
            if m.isdir():
                target.mkdir(parents=True, exist_ok=True)
            elif m.isfile():
                target.parent.mkdir(parents=True, exist_ok=True)
                with tar.extractfile(m) as src, open(target, "wb") as out:
                    shutil.copyfileobj(src, out)
                os.chmod(target, 0o755 if m.mode & 0o100 else 0o644)


def fetch(dest, entries, archives=None):
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "sdk.json").unlink(missing_ok=True)
    head = obtain(entries[HEADERS], dest, archives)
    glsl = obtain(entries[GLSLANG], dest, archives)
    for sub in ("include", "licenses", "src"):
        shutil.rmtree(dest / sub, ignore_errors=True)
    unpack(head, dest, lambda rel: rel.startswith(("include/vulkan/", "include/vk_video/")) and rel.endswith(".h"))
    unpack(head, dest / "licenses" / "Vulkan-Headers", lambda rel: rel == "LICENSE.md" or rel.startswith("LICENSES/"))
    unpack(glsl, dest / "src" / "glslang", lambda rel: True)
    lic = dest / "licenses" / "glslang"
    lic.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(dest / "src" / "glslang" / "LICENSE.txt", lic / "LICENSE.txt")
    if not (dest / "include/vulkan/vulkan_core.h").is_file():
        raise Problem(f"{HEADERS}: the archive holds no include/vulkan/vulkan_core.h")
    print(f"vk_sdk: headers and compiler source in {dest}")


def compiler(dest):
    return dest / "bin" / "glslang"


def build(dest, njobs):
    src = dest / "src" / "glslang"
    if not (src / "CMakeLists.txt").is_file():
        raise Problem(f"no compiler source in {src}: run `tools/pc/vk_sdk.py fetch` first", 2)
    if shutil.which("cmake") is None or shutil.which("ninja") is None:
        raise Problem("CMake and Ninja are needed to build the shader compiler (the SDL3 build needs them too)", 2)
    tree = dest / "glslang-build"
    args = ["cmake", "-S", str(src), "-B", str(tree), "-G", "Ninja"] + [f"-D{k}={v}" for k, v in GLSLANG_OPTIONS.items()]
    subprocess.run(["nice", "-n", "19"] + args, check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["nice", "-n", "19", "cmake", "--build", str(tree), "-j", str(njobs), "--target", "glslang-standalone"],
                   check=True, stdout=subprocess.DEVNULL)
    built = next((p for p in (tree / "StandAlone" / "glslang", tree / "StandAlone" / "glslangValidator") if p.is_file()), None)
    if built is None:
        raise Problem(f"the build left no StandAlone/glslang in {tree}")
    compiler(dest).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(built, compiler(dest))
    os.chmod(compiler(dest), 0o755)
    version = subprocess.run([str(compiler(dest)), "--version"], capture_output=True, text=True, check=True).stdout.splitlines()[0]
    print(f"vk_sdk: built {compiler(dest)} ({version})")


def swdriver(dest, archives=None, lock=LOCK):
    """Unpacks the pinned driver package into <dest>/swdriver (a folder this tool owns, replaced as a whole when the pin
    changes) and returns the driver file for the loader."""
    entry = next((t for t in json.loads(Path(lock).read_text())["tools"]
                  if t.get("optional") == TEST_GROUP and t["name"] == SWDRIVER), None)
    if entry is None or len(entry.get("sha256", "")) != 64:
        raise Problem(f"tools/tools.lock has no pinned {SWDRIVER!r} entry with \"optional\": \"{TEST_GROUP}\"", 2)
    out = dest / "swdriver"
    icd = out / "lvp_icd.json"
    mark = out / "package.sha256"
    if icd.is_file() and mark.is_file() and mark.read_text().strip() == entry["sha256"]:
        return icd
    if shutil.which("dpkg-deb") is None:
        raise Problem("dpkg-deb is needed to unpack the driver package (a Debian or Ubuntu system)", 2)
    dest.mkdir(parents=True, exist_ok=True)
    deb = obtain(entry, dest, archives)
    unpacked = out / ("root-" + entry["sha256"][:16])
    if not unpacked.is_dir():
        # dpkg-deb makes only the last folder of its target; a part folder so a broken unpack is never taken as whole
        out.mkdir(parents=True, exist_ok=True)
        part = out / (unpacked.name + ".part")
        shutil.rmtree(part, ignore_errors=True)
        subprocess.run(["dpkg-deb", "-x", str(deb), str(part)], check=True)
        part.rename(unpacked)
    libs = sorted(unpacked.rglob("libvulkan_lvp.so"))
    shipped = sorted(unpacked.rglob("lvp_icd*.json"))
    if not libs or not shipped:
        raise Problem(f"{SWDRIVER}: the package holds no libvulkan_lvp.so or no lvp_icd.json")
    data = json.loads(shipped[0].read_text())
    data["ICD"]["library_path"] = str(libs[0])
    icd.write_text(json.dumps(data, indent=2) + "\n")
    mark.write_text(entry["sha256"] + "\n")
    return icd


def missing(dest, entries):
    """What a complete folder for this lock lacks (empty list = complete)."""
    out = []
    for rel in ("include/vulkan/vulkan.h", "include/vulkan/vulkan_core.h", "licenses/Vulkan-Headers/LICENSE.md",
                "licenses/Vulkan-Headers/LICENSES/MIT.txt", "licenses/glslang/LICENSE.txt", "bin/glslang"):
        if not (dest / rel).is_file():
            out.append(rel)
    try:
        stamp = json.loads((dest / "sdk.json").read_text())
    except (OSError, ValueError):
        stamp = None
    if stamp is None or stamp.get("key") != sdk_key(entries):
        out.append("sdk.json (written by `build`; missing, or of another pin)")
    return out


KEPT_PREFIX = "tools-vkkit-"       # `tools-*`: a name MJS keeps in the farm's cache (docs/mjs.md, "Data paths")
KEPT_TREES = ("include", "licenses")
KEPT_SUMS = "SHA256SUMS"
# where the publisher puts a kept kit and the submit helpers look for it (tools/mjs/game_data.py's STORE: MJS stages a job's
# inputs from there and keeps `tools-*` names in the farm's cache)
KEPT_STORE = Path("/mjs/runs/mml-gamedata")
KEPT_NAME = re.compile(r"tools-vkkit-[0-9a-f]{16}")


def kept_in_store(lock_text, store=None):
    """The name of the kept kit for the lock LOCK_TEXT when STORE holds it, else None (no kit kept for this pin). The job
    that takes it checks it (check_kept); here only its presence is read. A lock that cannot be read raises Problem."""
    name = kept_name(lock_entries(text=lock_text))
    return name if (Path(KEPT_STORE if store is None else store) / name).is_dir() else None


def kept_name(entries):
    return KEPT_PREFIX + sdk_key(entries)


def kept_files(folder):
    """Every file of the kept kit FOLDER but SHA256SUMS, relative and sorted; anything that is no plain file or folder raises."""
    out = []
    for path in sorted(Path(folder).rglob("*")):
        if path.is_symlink() or not (path.is_file() or path.is_dir()):
            raise Problem(f"{path} is no plain file or folder")
        if path.is_file() and path.relative_to(folder).as_posix() != KEPT_SUMS:
            out.append(path.relative_to(folder).as_posix())
    return out


def kept_sums(folder):
    return "".join(f"{sha256_of(Path(folder) / rel)}  {rel}\n" for rel in kept_files(folder))


def check_kept(kept, entries):
    """Raises Problem with the reason when the kept kit KEPT may not be used for this lock (the rules: module text)."""
    kept = Path(kept)
    if kept.is_symlink() or not kept.is_dir():
        raise Problem(f"{kept} is no folder")
    try:
        key = json.loads((kept / "sdk.json").read_text()).get("key")
    except (OSError, ValueError, AttributeError) as e:
        raise Problem(f"its sdk.json cannot be read ({e})")
    if key != sdk_key(entries):
        raise Problem(f"it is of another pin (key {key}, tools/tools.lock gives {sdk_key(entries)})")
    try:
        listed = (kept / KEPT_SUMS).read_text()
    except OSError as e:
        raise Problem(f"its {KEPT_SUMS} cannot be read ({e})")
    if listed != kept_sums(kept):
        raise Problem(f"its files differ from its {KEPT_SUMS} (a changed, missing or added file)")
    head = kept / "archives" / archive_name(entries[HEADERS])
    if not head.is_file() or sha256_of(head) != entries[HEADERS]["sha256"]:
        raise Problem(f"it holds no {head.name} with the sha256 tools/tools.lock pins")
    members = {}
    with tarfile.open(head) as tar:
        for m in tar:
            parts = Path(m.name).parts
            if m.isfile() and len(parts) > 2 and parts[1] == "include" and m.name.endswith(".h"):
                with tar.extractfile(m) as src:
                    members[Path(*parts[1:]).as_posix()] = hashlib.sha256(src.read()).hexdigest()
    headers = [rel for rel in kept_files(kept) if rel.startswith("include/")]
    if not headers:
        raise Problem("it holds no header")
    for rel in headers:
        if members.get(rel) != sha256_of(kept / rel):
            raise Problem(f"its {rel} is not the pinned archive's")
    glslang = kept / "bin" / "glslang"
    if not glslang.is_file():
        raise Problem("it holds no bin/glslang")
    try:
        p = subprocess.run([str(glslang), "--version"], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Problem(f"its compiler does not start here ({e})")
    if p.returncode != 0:
        raise Problem(f"its compiler does not start here (exit status {p.returncode}: {(p.stderr or p.stdout).strip()[:200]})")


def keep(dest, entries, store):
    """Writes the kept form of the complete folder DEST as STORE/<kept_name> (once) and returns it, checked."""
    lacks = missing(dest, entries)
    if lacks:
        raise Problem(f"{dest} is incomplete ({'; '.join(lacks)}): run `make pc-vk-sdk` first", 3)
    out = Path(store) / kept_name(entries)
    if not out.exists():
        head = obtain(entries[HEADERS], dest)
        part = Path(store) / (out.name + f".part{os.getpid()}")
        shutil.rmtree(part, ignore_errors=True)
        part.mkdir(parents=True)
        for sub in KEPT_TREES:
            shutil.copytree(dest / sub, part / sub)
        (part / "bin").mkdir()
        shutil.copy2(compiler(dest), part / "bin" / "glslang")
        shutil.copyfile(dest / "sdk.json", part / "sdk.json")
        (part / "archives").mkdir()
        shutil.copyfile(head, part / "archives" / archive_name(entries[HEADERS]))
        (part / KEPT_SUMS).write_text(kept_sums(part))
        try:
            part.rename(out)
        except OSError:
            shutil.rmtree(part, ignore_errors=True)
            if not out.is_dir():
                raise
    check_kept(out, entries)
    return out


def restore(kept, dest, entries):
    """DEST made complete from the kept kit KEPT. A refused kit raises Problem and DEST is as it was."""
    kept, dest = Path(kept), Path(dest)
    check_kept(kept, entries)
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "sdk.json").unlink(missing_ok=True)
    for sub in (*KEPT_TREES, "bin"):
        shutil.rmtree(dest / sub, ignore_errors=True)
        shutil.copytree(kept / sub, dest / sub)
    os.chmod(compiler(dest), 0o755)
    shutil.copyfile(kept / "sdk.json", dest / "sdk.json")
    lacks = missing(dest, entries)
    if lacks:
        raise Problem(f"{dest} is incomplete after the restore: {'; '.join(lacks)}")


def stamp(dest, entries):
    data = {"key": sdk_key(entries), "tools": [{k: entries[n][k] for k in ("name", "url", "sha256")} for n in sorted(entries)]}
    (dest / "sdk.json").write_text(json.dumps(data, indent=2) + "\n")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("action", choices=("path", "fetch", "build", "check", "swdriver", "keep", "restore", "kept-name"))
    ap.add_argument("folder", nargs="?", type=Path, help="keep: the folder the kept kit goes into; restore: a kept kit")
    ap.add_argument("--archives", type=Path, help="fetch, swdriver: a folder that already holds the pinned archives (no download)")
    ap.add_argument("-j", type=int, default=jobs.PC_JOBS, help=f"build: parallel jobs (at most {jobs.PC_JOBS})")
    a = ap.parse_args(argv)
    try:
        entries = lock_entries()
        dest = sdk_dir(entries)
        if a.action == "path":
            print(dest)
        elif a.action == "fetch":
            fetch(dest, entries, a.archives)
        elif a.action == "swdriver":
            print(swdriver(dest, a.archives))
        elif a.action == "kept-name":
            print(kept_name(entries))
        elif a.action in ("keep", "restore"):
            if a.folder is None:
                raise Problem(f"{a.action} needs a folder", 2)
            if a.action == "keep":
                print(keep(dest, entries, a.folder))
            else:
                restore(a.folder, dest, entries)
                print(f"vk_sdk: {dest} restored from {a.folder}")
        elif a.action == "build":
            build(dest, max(1, min(a.j, jobs.PC_JOBS)))
            stamp(dest, entries)
        else:
            lacks = missing(dest, entries)
            if lacks:
                print(f"vk_sdk: {dest} is incomplete: " + "; ".join(lacks), file=sys.stderr)
                print("vk_sdk: run `make pc-vk-sdk` (tools/pc/vk_sdk.py fetch, then build)", file=sys.stderr)
                return 3
            print(f"vk_sdk: {dest} complete")
    except Problem as e:
        print(f"vk_sdk: error: {e}", file=sys.stderr)
        return e.code
    except subprocess.CalledProcessError as e:
        print(f"vk_sdk: error: {' '.join(map(str, e.cmd[:6]))} ... failed with {e.returncode}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
