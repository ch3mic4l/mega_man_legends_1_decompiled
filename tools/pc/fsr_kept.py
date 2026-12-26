#!/usr/bin/env python3
"""The kept form of AMD's finished FSR kit (m7-gatevk20afix1): so that a gate job neither downloads 254 MB nor compiles 1152
shaders. What tools/pc/vk_sdk.py `keep` and `restore` do for the Vulkan kit, for the folder tools/pc/fsr_sdk.py builds.

    .venv/bin/python tools/pc/fsr_kept.py kept-name        print `tools-fsrkit-<key>` for this checkout (and nothing else)
    .venv/bin/python tools/pc/fsr_kept.py keep DIR         the complete kit folder's kept form as DIR/<name>; written once: an existing
                                                           one is checked and left. Prints the folder
    .venv/bin/python tools/pc/fsr_kept.py restore KEPT     the kit folder from a kept kit, after checking it; a refused one changes nothing

<key> is fsr_sdk.identity()'s: both pin groups of tools/tools.lock, the bytes of fsr_sdk.py and of tools/pc/fsr/*, and every
setting. So a changed shim or script names another kit, which is not kept until somebody publishes it.

What is kept (Linux target only): the four records, every file they answer for, the kit's unpacked source (its headers compile
tools/pc/fsr_link_test.cpp) and the licences; not the archives, the objects or the shader compiler's build tree. Nothing of it is
ever in git or in the checkout (docs/legal.md).

A kept kit is taken only when all of this holds, else it is refused with the reason: SHA256SUMS lists exactly its files and every
checksum fits; fsr_sdk.missing() finds nothing (each record whole, of exactly this checkout's identity, each file with its
recorded checksum); and fsr_sdk's licence rule holds again on the kept files: the licence list parses, MIT.txt is its text, and
every file of the kit's source is on it. The library is a build product, so no pin of the lock can name it: its two checksums guard
the copy, and the pins it was made from are in its records.

Exit 0; 1 a refused kit; 2 usage or environment; 3 `keep` of an incomplete folder.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import fsr_sdk  # noqa: E402
import vk_sdk  # noqa: E402
from vk_sdk import Problem  # noqa: E402

TARGET = "linux"
PREFIX = "tools-fsrkit-"            # `tools-*`: a name MJS keeps in the farm's cache (docs/mjs.md, "Data paths")
NAME = re.compile(r"tools-fsrkit-[0-9a-f]{16}")
SOURCE = "src/kit"
LICENCES = "licenses"
SCRIPT = "tools/pc/fsr_kept.py"


def this_identity():
    return fsr_sdk.identity(fsr_sdk.lock_entries(), vk_sdk.lock_entries(), fsr_sdk.own_files())


def kept_name(ident):
    return PREFIX + ident["key"]


def wanted(dest):
    """The files of the complete folder DEST that its kept form holds, relative and sorted."""
    out = set(fsr_sdk.record_forms(TARGET))
    for name in fsr_sdk.record_forms(TARGET):
        out |= set(fsr_sdk.read_json(dest / name)["files"])
    for sub in (SOURCE, LICENCES):
        out |= {p.relative_to(dest).as_posix() for p in (dest / sub).rglob("*") if p.is_file()}
    return sorted(out)


def check_licence(folder):
    """fsr_sdk.fetch()'s licence rule on a finished folder."""
    lic = folder / LICENCES / "FidelityFX-SDK"
    try:
        listed, notice = fsr_sdk.mit_list((lic / "license.md").read_text(encoding="utf-8", errors="replace"))
        mit = (lic / "MIT.txt").read_text()
    except OSError as e:
        raise Problem(f"its licence files cannot be read ({e})")
    if mit != notice:
        raise Problem("its MIT.txt is not the text of its license.md")
    used = [p.relative_to(folder / SOURCE).as_posix() for p in (folder / SOURCE).rglob("*") if p.is_file()]
    strange = sorted(u for u in used if u not in listed and u != fsr_sdk.LICENSE_DOC)
    if strange:
        raise Problem(f"its {SOURCE}/{strange[0]} is not on the kit's MIT list")


def check_kept(kept, ident):
    """Raises Problem with the reason when the kept kit KEPT may not be used for the identity IDENT."""
    kept = Path(kept)
    if kept.is_symlink() or not kept.is_dir():
        raise Problem(f"{kept} is no folder")
    try:
        listed = (kept / vk_sdk.KEPT_SUMS).read_text()
        sums = vk_sdk.kept_sums(kept)
    except OSError as e:
        raise Problem(f"its files cannot be read ({e})")
    if listed != sums:
        raise Problem(f"its files differ from its {vk_sdk.KEPT_SUMS} (a changed, missing or added file)")
    faults = fsr_sdk.missing(kept, ident, TARGET)
    if faults:
        raise Problem(f"it is no finished kit of this checkout: {faults[0]}")
    if set(vk_sdk.kept_files(kept)) != set(wanted(kept)):
        raise Problem("it holds a file no record, source or licence folder accounts for")
    check_licence(kept)


def copy(source, dest):
    for rel in wanted(source):
        (dest / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source / rel, dest / rel)


def keep(dest, ident, store):
    """Writes the kept form of the complete folder DEST as STORE/<kept_name> (once) and returns it, checked."""
    lacks = fsr_sdk.missing(dest, ident, TARGET)
    if lacks:
        raise Problem(f"{dest} is incomplete ({'; '.join(lacks)}): run `make pc-vk-sdk pc-fsr-sdk` first", 3)
    out = Path(store) / kept_name(ident)
    if not out.exists():
        part = Path(store) / (out.name + f".part{os.getpid()}")
        shutil.rmtree(part, ignore_errors=True)
        part.mkdir(parents=True)
        copy(dest, part)
        (part / vk_sdk.KEPT_SUMS).write_text(vk_sdk.kept_sums(part))
        try:
            part.rename(out)
        except OSError:
            shutil.rmtree(part, ignore_errors=True)
            if not out.is_dir():
                raise
    check_kept(out, ident)
    return out


def restore(kept, dest, ident):
    """DEST made complete from the kept kit KEPT. A refused kit raises Problem and DEST is as it was."""
    kept, dest = Path(kept), Path(dest)
    check_kept(kept, ident)
    for name in fsr_sdk.record_forms(TARGET):       # the records go first and come last: a cut copy is an incomplete folder
        (dest / name).unlink(missing_ok=True)
    for sub in ("src", LICENCES, "gen", "lib", "bin"):
        shutil.rmtree(dest / sub, ignore_errors=True)
    records = set(fsr_sdk.record_forms(TARGET))
    for rel in sorted(wanted(kept), key=lambda r: r in records):
        (dest / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(kept / rel, dest / rel)
    lacks = fsr_sdk.missing(dest, ident, TARGET)
    if lacks:
        raise Problem(f"{dest} is incomplete after the restore: {'; '.join(lacks)}")


def build(dest, vk_dest, ident, njobs):
    """The folder from the pinned archives (the network) when no kept kit is there. A Vulkan kit that was restored from its kept
    form has no shader compiler source, which this build needs: it is fetched and verified here."""
    entries, vk_entries = fsr_sdk.lock_entries(), vk_sdk.lock_entries()
    source = Path(vk_dest) / "src" / "glslang"
    if not (source / "CMakeLists.txt").is_file():
        vk_sdk.unpack(vk_sdk.obtain(vk_entries[vk_sdk.GLSLANG], Path(vk_dest)), source, lambda _rel: True)
    if not fsr_sdk.is_fetched(dest, ident):
        fsr_sdk.fetch(dest, entries, ident)
    fsr_sdk.build(dest, Path(vk_dest), ident, TARGET, njobs)


def kept_in_store(root, store=None):
    """The name of the kept kit for the checkout (or unpacked revision) ROOT when STORE holds it, else None. ROOT's own script
    names it, in its own process: the identity holds that script's settings. A tree without the script has no kept kit; a script that
    fails raises Problem."""
    script = Path(root) / SCRIPT
    if not script.is_file():
        return None
    try:
        p = subprocess.run([sys.executable, str(script), "kept-name"], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Problem(f"{script} kept-name could not run ({e})")
    name = p.stdout.strip()
    if p.returncode != 0 or not NAME.fullmatch(name):
        raise Problem(f"{script} kept-name: exit status {p.returncode}: {(p.stderr or p.stdout).strip()[-200:]}")
    return name if (Path(vk_sdk.KEPT_STORE if store is None else store) / name).is_dir() else None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("action", choices=("kept-name", "keep", "restore"))
    ap.add_argument("folder", nargs="?", type=Path, help="keep: the folder the kept kit goes into; restore: a kept kit")
    a = ap.parse_args(argv)
    try:
        ident = this_identity()
        if a.action == "kept-name":
            print(kept_name(ident))
            return 0
        if a.folder is None:
            raise Problem(f"{a.action} needs a folder", 2)
        dest = fsr_sdk.sdk_dir(ident["key"])
        if a.action == "keep":
            print(keep(dest, ident, a.folder))
        else:
            restore(a.folder, dest, ident)
            print(f"fsr_kept: {dest} restored from {a.folder}")
    except Problem as e:
        print(f"fsr_kept: error: {e}", file=sys.stderr)
        return e.code
    return 0


if __name__ == "__main__":
    sys.exit(main())
