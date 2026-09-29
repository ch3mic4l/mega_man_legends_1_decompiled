#!/usr/bin/env python3
"""Rebuild the 205 CDDATA/DAT archives from unpacked non-code chunks plus the built overlay payloads.

  build_arc.py unpack [--version us] [NAME ...]   split extracted archives into extract/<v>/arc/<NAME>/
  build_arc.py pack NAME -o OUT [--payload CHUNK=FILE ...]   rebuild one archive

`unpack` runs tools/mmlarc.py's own splitter, but leaves out the data file of every code chunk (the
chunks config/overlays.<version>.yaml lists): the unpacked directory holds no code bytes, so a
rebuilt archive cannot pick up the extracted payload by accident. The manifest still describes the
chunk (header fields, stride); it just has no file behind it. An unpacked directory is current only
when its manifest is newer than the inputs and every file the manifest references (other than the code
payloads) exists with its declared length; otherwise it is unpacked again.

`pack` reads the manifest and data files, takes each code chunk's payload from a file the caller
names (the built build/<v>/ovl/<id>.bin), and asks mmlarc to rebuild the archive. It fails, naming
the archive and chunk, when

  - a code chunk of overlays.<version>.yaml has no --payload, or a --payload names any other chunk;
  - a code chunk of overlays.<version>.yaml is not a real payload-bearing chunk of the manifest (a
    sentinel, or past its end), or shares its payload file with another chunk;
  - a payload's length differs from the chunk's: the file is not resized. A different length would
    move every later chunk and, on the disc, every later file's LBA, so growth belongs to the
    disc-image step. The chunk header's `size` is also left alone, because it is the payload's
    unpadded length and the built file (sector-padded) cannot tell it. A shiftable build that
    resizes an overlay will have to recompute `size`/`sectors` (and check the header `size` fits in
    the last sector, as the check below does now) and the offsets that follow.
  - the header's declared `size`/`sectors` do not describe the payload (size within its last
    sector, sectors = payload sectors + 1), or the chunk is not a type-0 chunk at the overlay's
    load address.
"""
import argparse
import concurrent.futures
import os
import shutil
import sys
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mmlarc  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
TOOL_FILES = (Path(__file__).resolve(), Path(mmlarc.__file__).resolve())
UNPACK_JOBS = int(os.environ.get("MML_ARC_JOBS", "4"))

try:
    _Loader = yaml.CSafeLoader
except AttributeError:  # PyYAML without libyaml
    _Loader = yaml.SafeLoader


def overlays_yaml(version):
    return ROOT / "config" / f"overlays.{version}.yaml"


def archive_dir(version):
    return ROOT / "extract" / version / "disc" / "CDDATA" / "DAT"


def arc_dir(version, name):
    return ROOT / "extract" / version / "arc" / name


def out_path(version, name):
    """Where the rebuilt archive goes: a layout mirroring the disc, for the image step."""
    return f"build/{version}/disc/CDDATA/DAT/{name}"


def all_archives(version="us"):
    """Names of every archive under the extracted disc's DAT directory, sorted."""
    return sorted(p.name for p in archive_dir(version).glob("*.BIN"))


def code_chunks(version="us"):
    """{archive name: {chunk index: unit dict}} for every code chunk of the overlay inventory
    (all `archives:` entries of every unit, not just the first)."""
    units = yaml.load(overlays_yaml(version).read_text(), Loader=_Loader)["units"]
    out = {}
    for unit in units:
        for ref in unit["archives"]:
            slot = out.setdefault(ref["archive"], {})
            if ref["chunk"] in slot:
                raise ValueError(f"{ref['archive']} chunk {ref['chunk']} is listed for both "
                                 f"{slot[ref['chunk']]['id']} and {unit['id']}")
            slot[ref["chunk"]] = unit
    return out


def manifest_path(version, name):
    return arc_dir(version, name) / "manifest.yaml"


def load_manifest(version, name):
    return yaml.load(manifest_path(version, name).read_text(), Loader=_Loader)


def data_files(manifest, skip=()):
    """[(file name, declared length)] of every file the manifest references, in chunk order, without
    the payload files of the chunk indices in `skip` (the code chunks, which are not stored)."""
    found = []
    for index, entry in enumerate(manifest["chunks"]):
        for key in ("payload_file", "inline_data_file", "clut_file"):
            fname = entry.get(key)
            if fname is None or (key == "payload_file" and index in skip):
                continue
            found.append((fname, entry[key.replace("_file", "_size")]))
    return found


def is_stale(version, name, extra_inputs=()):
    """True unless the unpacked copy is complete and current: the manifest exists, parses and is no
    older than the archive, the tools and the inventory (which decides which chunks are left out),
    and every non-code file it references exists with its declared length."""
    manifest = manifest_path(version, name)
    if not manifest.exists():
        return True
    stamp = manifest.stat().st_mtime
    inputs = [archive_dir(version) / name, overlays_yaml(version), *TOOL_FILES, *extra_inputs]
    if any(p.stat().st_mtime > stamp for p in inputs):
        return True
    try:
        listed = data_files(load_manifest(version, name), code_chunks(version).get(name, {}))
    except (yaml.YAMLError, KeyError, TypeError):
        return True
    d = arc_dir(version, name)
    for fname, size in listed:
        try:
            if (d / fname).stat().st_size != size:
                return True
        except OSError:
            return True
    return False


def unpack_one(version, name):
    """Split one archive into extract/<version>/arc/<name>/ without the code chunks' data files.
    The manifest is written last, so a directory without one is an interrupted unpack."""
    skip = code_chunks(version).get(name, {})
    data = (archive_dir(version) / name).read_bytes()
    manifest, files = mmlarc.build_manifest(data)
    for index in skip:
        entry = manifest["chunks"][index] if index < len(manifest["chunks"]) else None
        if entry is None or entry["type"] != 0 or entry["payload_file"] is None:
            raise ValueError(f"{name}: chunk {index} is listed as code but is not a type-0 chunk with a payload")
        del files[entry["payload_file"]]
    out = arc_dir(version, name)
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    for fname, content in files.items():
        (out / fname).write_bytes(content)
    (out / "manifest.yaml").write_text(yaml.safe_dump(manifest, sort_keys=False))
    return name


def ensure_unpacked(version, names, force=False, jobs=UNPACK_JOBS):
    """Unpack every archive in `names` whose unpacked copy is missing or stale; returns their names."""
    todo = [n for n in names if force or is_stale(version, n)]
    if not todo:
        return []
    for n in todo:
        if not (archive_dir(version) / n).exists():
            raise SystemExit(f"{(archive_dir(version) / n).relative_to(ROOT)} is missing (run `make extract`)")
    with concurrent.futures.ProcessPoolExecutor(max_workers=max(1, min(jobs, len(todo)))) as pool:
        list(pool.map(unpack_one, [version] * len(todo), todo, chunksize=8))
    return todo


def data_inputs(version, name):
    """The unpacked files a pack of `name` reads (manifest first), as repo-relative posix paths.
    They come from the manifest's references, not the directory listing, so a file that has gone
    missing still appears here (and ninja notices) instead of dropping out of the graph."""
    d = arc_dir(version, name)
    manifest = load_manifest(version, name)
    names = dict.fromkeys(f for f, _ in data_files(manifest, code_chunks(version).get(name, {})))
    return [(d / f).relative_to(ROOT).as_posix() for f in ["manifest.yaml", *names]]


def check_code_chunk(name, index, entry, payload, unit):
    """Raise ValueError unless `payload` can stand in for the code chunk described by `entry`."""
    where = f"{name} chunk {index} ({unit['id']})"
    if entry["type"] != 0 or entry["param"] != int(unit["vram"], 16):
        raise ValueError(f"{where}: manifest has type {entry['type']}, load address {entry['param']:#x}; "
                         f"expected type 0 at {unit['vram']}")
    declared = entry["payload_size"]
    if len(payload) != declared:
        raise ValueError(f"{where}: built payload is {len(payload):#x} bytes, the chunk holds {declared:#x}; "
                         "packing does not resize a chunk (docs/PLAN.md 2.2, tools/build_arc.py)")
    sectors = 1 + len(payload) // mmlarc.HEADER_SIZE
    fits = 0 <= len(payload) - entry["size"] < mmlarc.HEADER_SIZE
    if entry["sectors"] != sectors or not fits:
        raise ValueError(f"{where}: header says size {entry['size']:#x}, sectors {entry['sectors']} but the "
                         f"payload has {len(payload):#x} bytes ({sectors} sectors with the header)")


def pack_archive(version, name, payloads):
    """Archive bytes for `name`: unpacked data plus `payloads` {chunk index: bytes} for its code chunks."""
    expected = code_chunks(version).get(name, {})
    if set(payloads) != set(expected):
        missing, extra = sorted(set(expected) - set(payloads)), sorted(set(payloads) - set(expected))
        raise ValueError(f"{name}: code chunks are {sorted(expected)} (overlays.{version}.yaml), payloads given "
                         f"for {sorted(payloads)}" + (f"; missing {missing}" if missing else "")
                         + (f"; not code chunks {extra}" if extra else ""))
    d = arc_dir(version, name)
    manifest = load_manifest(version, name)
    chunks = manifest["chunks"]
    files = {}                      # code payloads first: one distinct file per code chunk
    for index in sorted(expected):
        unit = expected[index]
        if index >= len(chunks):
            raise ValueError(f"{name} chunk {index} ({unit['id']}): listed as code but the archive has "
                             f"{len(chunks)} chunks")
        entry = chunks[index]
        if entry["payload_file"] is None:
            raise ValueError(f"{name} chunk {index} ({unit['id']}): listed as code but the chunk holds no "
                             f"payload (type {entry['type']})")
        check_code_chunk(name, index, entry, payloads[index], unit)
        if entry["payload_file"] in files:
            raise ValueError(f"{name} chunk {index} ({unit['id']}): payload file {entry['payload_file']} is "
                             "also another code chunk's")
        files[entry["payload_file"]] = payloads[index]
    code_names = set(files)
    for fname, _ in data_files(manifest, expected):
        if fname in code_names:
            raise ValueError(f"{name}: {fname} is a code chunk's payload file and another chunk refers to it too")
        if fname not in files:
            files[fname] = (d / fname).read_bytes()
    return mmlarc.pack_manifest(manifest, files)


def cmd_unpack(args):
    names = args.names or all_archives(args.version)
    written = ensure_unpacked(args.version, names, force=args.force)
    print(f"build_arc: unpacked {len(written)}, {len(names) - len(written)} current")
    return 0


def cmd_pack(args):
    payloads = {}
    for spec in args.payload:
        index, sep, path = spec.partition("=")
        if not sep or not index.isdigit():
            raise SystemExit(f"--payload wants CHUNK=FILE, got {spec!r}")
        payloads[int(index)] = Path(path).read_bytes()
    try:
        data = pack_archive(args.version, args.name, payloads)
    except (ValueError, FileNotFoundError) as exc:
        raise SystemExit(f"build_arc: {exc}")
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_name(out.name + ".tmp")
    tmp.write_bytes(data)
    tmp.replace(out)
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("unpack", help="split extracted archives into extract/<version>/arc/<NAME>/")
    p.add_argument("names", nargs="*", help="archive names (default: all 205)")
    p.add_argument("--force", action="store_true")
    p.set_defaults(func=cmd_unpack)
    p = sub.add_parser("pack", help="rebuild one archive")
    p.add_argument("name")
    p.add_argument("-o", "--output", required=True)
    p.add_argument("--payload", action="append", default=[], metavar="CHUNK=FILE",
                   help="built payload for a code chunk (repeatable)")
    p.set_defaults(func=cmd_pack)
    args = ap.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
