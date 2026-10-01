#!/usr/bin/env python3
"""Write the built files into a copy of the user's disc image, at their original LBAs.

  patch_image.py --version us [-o build/us/MML.bin] BUILT_FILE [BUILT_FILE ...]   (or @response-file)

The base image (config/disc.<v>.yaml `bin`, derived from the user's CHD, read only) is copied to the
output, then every sector of every named file is rewritten: the sync, header (MSF) and XA subheader
of the base sector are kept (the subheader flags belong to the mastering), the user data comes from
the built file, and the EDC and ECC are computed again (tools/disc/cdsector.py) even when the data is
unchanged, so a matching check proves the generator. Sectors of other files (XA/STR Form 2 audio and
video, the ISO9660 structures, license area, SYSTEM.CNF) are copied unchanged. The output next to it
is a .cue naming the new BIN (the base cue, config `cue`, with its FILE name replaced).

The user's disc (golden rule 5) is never written: the BIN, the CHD it came from and the source cue
are protected destinations, and an output or cue path that is one of them (same path after resolving
`..` and symlinks, or the same file through a hard link) is refused before anything is written. So is
any output whose directory, once resolved (`..` and symlinked directories), is the directory of one of
them or inside it (`disks/<v>/`): no file, temporary file or subdirectory is created there, and the
output directory is created from the resolved path so `..` cannot make directories elsewhere. Both
outputs are staged in exclusively created temporary files next to them and then `os.replace`d, so an
existing symlink or hard link at the destination is replaced as a directory entry, never written through.

A built file is matched to the disc by its path under build/<v>/ (or --build-dir, for a build tree made by
`configure.py --build-dir`): `disc/CDDATA/DAT/X.BIN` is the
file `disc/CDDATA/DAT/X.BIN` of extract/<v>/disc.xml, and a top-level path (`SLUS_006.03`) is
`disc/SLUS_006.03`. LBAs come from disc.xml; the size of the extent comes from the ISO9660
directory of the base image, which must agree with disc.xml on the LBA.

Sizes (gate D7, docs/PLAN.md): a built file must be exactly as large as the original. A larger file
would run into the next file (growth needs mkpsxiso and a new LBA layout: a user decision, not done
here); a smaller one is rejected as well, because the ISO9660 directory record still holds the
original size and this step does not rewrite directories. Every sector written must be Mode 2 Form 1
in the base image, else the step fails naming the LBA.

Sectors are encoded in parallel (MML_DISC_JOBS processes, default 4).
"""
import argparse
import collections
import concurrent.futures
import os
import re
import shutil
import struct
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cdsector  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
ISO_SECTOR = 2048
PREFIX = cdsector.DATA_OFF  # sync + header + subheader: kept from the base sector
CHUNK_SECTORS = 64
COPY_BUFFER = 16 << 20
JOBS = int(os.environ.get("MML_DISC_JOBS", "4"))


class DiscError(Exception):
    pass


def read_user_sector(f, lba, sector_size):
    """The 2048 user bytes of a Mode 2 Form 1 sector."""
    f.seek(lba * sector_size + PREFIX)
    return f.read(ISO_SECTOR)


def iso_files(f, sector_size):
    """{path: (lba, size)} of every file in the ISO9660 directory tree of the image (path as
    'CDDATA/DAT/X.BIN', version suffix ';1' removed). Reads the primary volume descriptor at LBA 16."""
    pvd = read_user_sector(f, 16, sector_size)
    if pvd[0] != 1 or pvd[1:6] != b"CD001":
        raise DiscError("no ISO9660 primary volume descriptor at LBA 16")
    root = pvd[156:190]
    found = {}

    def walk(lba, size, prefix):
        data = b"".join(read_user_sector(f, lba + i, sector_size) for i in range((size + ISO_SECTOR - 1) // ISO_SECTOR))
        pos = 0
        while pos < size:
            length = data[pos]
            if length == 0:  # records do not cross sector boundaries: padding, skip to the next one
                pos = (pos // ISO_SECTOR + 1) * ISO_SECTOR
                continue
            rec = data[pos:pos + length]
            pos += length
            ext_lba, ext_size = struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
            flags, name_len = rec[25], rec[32]
            name = rec[33:33 + name_len]
            if name in (b"\0", b"\1"):  # . and ..
                continue
            name = name.decode("ascii").split(";")[0]
            path = prefix + name
            if flags & 2:
                walk(ext_lba, ext_size, path + "/")
            else:
                found[path] = (ext_lba, ext_size)

    walk(struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], "")
    return found


def xml_files(xml_path):
    """{source path as dumpsxiso wrote it ('disc/CDDATA/DAT/X.BIN'): lba} from disc.xml."""
    out = {}

    def walk(el):
        for child in el:
            if child.tag == "file":
                out[child.get("source")] = int(child.get("offs"))
            elif child.tag == "dir":
                walk(child)

    walk(ET.parse(xml_path).getroot().find("track").find("directory_tree"))
    return out


def disc_source(built, build_dir):
    """The disc.xml `source` of a built file: its path under build_dir, with `disc/` in front for
    the top-level EXEs."""
    rel = Path(os.path.abspath(built)).relative_to(os.path.abspath(build_dir)).as_posix()
    return rel if rel.startswith("disc/") else "disc/" + rel


def plan(built_files, build_dir, xml, iso, sector_size, base):
    """[(path, source, lba, sectors, size)] for the built files, validated against the disc."""
    entries, seen = [], {}
    for built in built_files:
        source = disc_source(built, build_dir)
        if source not in xml:
            raise DiscError(f"{built}: {source} is not in disc.xml")
        if source in seen:
            raise DiscError(f"{built} and {seen[source]} are both {source}")
        seen[source] = built
        iso_path = source[len("disc/"):]
        if iso_path not in iso:
            raise DiscError(f"{built}: {iso_path} is not in the ISO9660 directory of the base image")
        lba, size = iso[iso_path]
        if lba != xml[source]:
            raise DiscError(f"{source}: disc.xml says LBA {xml[source]}, the ISO9660 directory says {lba}")
        actual = os.path.getsize(built)
        if actual > size:
            raise DiscError(f"{built}: {actual} bytes, the original extent of {source} is {size}. "
                            "A larger file needs a new LBA layout (gate D7, a user decision): not done here")
        if actual != size:
            raise DiscError(f"{built}: {actual} bytes, {source} is {size} in the ISO9660 directory "
                            "(a different size needs its directory record rewritten: not done here)")
        entries.append((built, source, lba, (size + ISO_SECTOR - 1) // ISO_SECTOR, size))
    entries.sort(key=lambda e: e[2])
    for a, b in zip(entries, entries[1:]):
        if a[2] + a[3] > b[2]:
            raise DiscError(f"{a[1]} (LBA {a[2]}+{a[3]}) overlaps {b[1]} (LBA {b[2]})")
    return entries


def encode_chunk(args):
    """Worker: `prefixes` (n x 24 bytes of the base sectors) + `data` (n x 2048) -> n x 2352 bytes."""
    prefixes, data = args
    out = bytearray()
    for i in range(len(data) // ISO_SECTOR):
        sector = bytearray(prefixes[i * PREFIX:(i + 1) * PREFIX]) + data[i * ISO_SECTOR:(i + 1) * ISO_SECTOR]
        sector += bytes(cdsector.SECTOR - len(sector))
        out += cdsector.encode_form1(sector)
    return bytes(out)


def chunks(base, entries, sector_size):
    """Yield (offset in the image, prefixes, data) of up to CHUNK_SECTORS sectors of each file, lazily
    (one file's content in memory at a time)."""
    for path, source, lba, sectors, size in entries:
        content = Path(path).read_bytes()
        content += bytes(sectors * ISO_SECTOR - len(content))
        for first in range(0, sectors, CHUNK_SECTORS):
            n = min(CHUNK_SECTORS, sectors - first)
            base.seek((lba + first) * sector_size)
            raw = base.read(n * sector_size)
            if len(raw) != n * sector_size:
                raise DiscError(f"{source}: the base image ends inside its extent")
            prefixes = bytearray()
            for i in range(n):
                sector = raw[i * sector_size:(i + 1) * sector_size]
                if sector[:12] != cdsector.SYNC or not cdsector.is_form1(sector):
                    raise DiscError(f"{source}: LBA {lba + first + i} is not a Mode 2 Form 1 sector in the base image")
                prefixes += sector[:PREFIX]
            yield (lba + first) * sector_size, bytes(prefixes), content[first * ISO_SECTOR:(first + n) * ISO_SECTOR]


def encode_all(base, entries, sector_size, pool, window):
    """Yield (offset, encoded sectors) in order, with up to `window` chunks in flight."""
    pending = collections.deque()
    for offset, prefixes, data in chunks(base, entries, sector_size):
        pending.append((offset, pool.submit(encode_chunk, (prefixes, data))))
        if len(pending) >= window:
            offset, fut = pending.popleft()
            yield offset, fut.result()
    while pending:
        offset, fut = pending.popleft()
        yield offset, fut.result()


def cue_text(base_cue, out_bin):
    """The base cue with its FILE name replaced by the output BIN's."""
    text = base_cue.read_text()
    new, n = re.subn(r'FILE\s+"[^"]*"', f'FILE "{out_bin.name}"', text)
    if n != 1:
        raise DiscError(f"{base_cue}: expected one FILE line")
    return new


def protected_paths(cfg):
    """What must never be a destination: the base BIN, the CHD it was made from, the source cue."""
    return [ROOT / cfg[key] for key in ("bin", "chd", "cue") if cfg.get(key)]


def refuse_protected(dest, protected):
    """Fail if `dest` is (or aliases) a protected file: same path once `..` and symlinks are resolved,
    or the same file (device and inode) through a hard link or a symlink."""
    resolved = Path(os.path.realpath(dest))
    for prot in protected:
        same = resolved == Path(os.path.realpath(prot))
        if not same:
            try:
                same = os.path.samefile(dest, prot)
            except OSError:  # one of them does not exist: nothing to alias
                pass
        if same:
            raise DiscError(f"{dest} is {prot} (a protected file: the user's disc is never written)")


def refuse_protected_dir(directory, protected):
    """Fail if the resolved `directory` is, or is inside, the directory of a protected file: nothing
    (output, temporary file, new subdirectory) may be created in the user's disc directory."""
    for prot in protected:
        home = Path(os.path.realpath(prot.parent))
        if directory == home or home in directory.parents:
            raise DiscError(f"{directory} is inside {home} (the directory of {prot.name}: "
                            "a protected location, the user's disc directory is never written)")


def resolve_output(out_bin, protected):
    """The output BIN as an absolute path with `..` and symlinked directories resolved (the file name
    itself is kept: an existing entry there is replaced, never followed). Refused before any mkdir or
    temporary file when it is a protected file or in a protected directory."""
    if out_bin.name in ("", ".", ".."):
        raise DiscError(f"{out_bin}: not a file name")
    directory = Path(os.path.realpath(out_bin.parent))
    refuse_protected_dir(directory, protected)
    return directory / out_bin.name


def stage(directory, name):
    """An exclusively created temporary file next to the destination: (fd, path). mkstemp opens it
    O_EXCL at an unpredictable name, so nothing that already exists is ever written through."""
    fd, tmp = tempfile.mkstemp(prefix=name + ".", suffix=".tmp", dir=directory)
    umask = os.umask(0)
    os.umask(umask)
    os.fchmod(fd, 0o666 & ~umask)
    return fd, Path(tmp)


def patch(cfg, built_files, out_bin, xml_path, build_dir, jobs=JOBS):
    sector_size = cfg["sector_size"]
    base_path = ROOT / cfg["bin"]
    if not base_path.exists():
        raise DiscError(f"{cfg['bin']} not found (run `make extract`)")
    base_cue = ROOT / cfg["cue"]
    protected = protected_paths(cfg)
    refuse_protected(out_bin, protected)
    out_bin = resolve_output(out_bin, protected)
    out_cue = out_bin.with_suffix(".cue")
    for dest in (out_bin, out_cue):
        refuse_protected(dest, protected)
    if os.path.realpath(out_bin) == os.path.realpath(out_cue):
        raise DiscError(f"the output BIN and cue are the same file: {out_bin}")
    cue = cue_text(base_cue, out_bin)
    out_bin.parent.mkdir(parents=True, exist_ok=True)
    staged = []
    try:
        with open(base_path, "rb") as base:
            entries = plan(built_files, build_dir, xml_files(xml_path), iso_files(base, sector_size), sector_size, base)
            fd, tmp_bin = stage(out_bin.parent, out_bin.name)
            staged.append(tmp_bin)
            rewritten = 0
            with os.fdopen(fd, "r+b") as out, concurrent.futures.ProcessPoolExecutor(max_workers=jobs) as pool:
                base.seek(0)
                shutil.copyfileobj(base, out, COPY_BUFFER)
                for offset, encoded in encode_all(base, entries, sector_size, pool, 4 * jobs):
                    out.seek(offset)
                    out.write(encoded)
                    rewritten += len(encoded) // sector_size
        fd, tmp_cue = stage(out_cue.parent, out_cue.name)
        staged.append(tmp_cue)
        with os.fdopen(fd, "w") as f:
            f.write(cue)
        os.replace(tmp_bin, out_bin)
        os.replace(tmp_cue, out_cue)
    finally:
        for tmp in staged:
            tmp.unlink(missing_ok=True)
    return len(entries), rewritten


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                 fromfile_prefix_chars="@")
    ap.add_argument("--version", default="us")
    ap.add_argument("--build-dir", help="the build tree the built files are matched under (default build/<v>)")
    ap.add_argument("-o", "--output", help="output BIN (default <build dir>/MML.bin)")
    ap.add_argument("files", nargs="+", help="built files to write (or @response-file, one path per line)")
    args = ap.parse_args(argv)

    cfg = yaml.safe_load((ROOT / "config" / f"disc.{args.version}.yaml").read_text())
    build_dir = ROOT / (args.build_dir or f"build/{args.version}")
    out = Path(args.output) if args.output else build_dir / "MML.bin"
    xml_path = ROOT / cfg["extract_dir"]
    xml_path = xml_path.with_name("disc.xml")
    try:
        files, sectors = patch(cfg, args.files, out, xml_path, build_dir)
    except DiscError as e:
        print(f"patch_image: {e}", file=sys.stderr)
        return 1
    print(f"patch_image: {out}: wrote {files} files, {sectors} sectors with fresh EDC/ECC")
    return 0


if __name__ == "__main__":
    sys.exit(main())
