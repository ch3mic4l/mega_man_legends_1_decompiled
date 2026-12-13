#!/usr/bin/env python3
"""Stable content-addressed tool layers for portable MJS jobs (m7-toollayers1; user 2026-12-11 22:5x: "Keep all tools needed
on the farm network so we don't have to keep reuploading them").

A layer is a folder `<prefix>-<sha256>` holding exactly one file, `layer.tar`, whose sha256 is the folder name's hash. MJS
keeps one farm copy (and one copy per home host) of each such name and reuses it for every later job that names it as an
`--input` (MJS README, "Input files" and "Kept in the farm cache"): the folder never changes once complete, its name
changes when its content changes and only then, and it holds no link or special file (a folder holding one is not cached).
The tar is deterministic: sorted members, mtime 0, uid/gid 0, no owner names, mode 0755 (executable source) or 0644, no
compression. Links inside a tar would be fine; none are written.

Layers of the portable code half (portable_code.py; boundaries chosen so a common change re-uploads one layer):

  tools-python-<sha>    the venv's base interpreter (py/bin/python3), its standard library (no tests/Tk/curses/readline),
                        libpython and the non-glibc libraries they load (lib/)
  tools-venv-<sha>      the venv's site-packages (py/lib/pythonX.Y/site-packages) and the libraries its native modules load
                        that the python layer does not already carry
  tools-binutils-<sha>  ninja, make, git, configure.CPP's cpp (driver + cc1 under sys/), the mipsel binutils, their libraries,
                        and the preparing host's gcc sanitizer runtimes (libasan, libubsan as lib/<SONAME>, the names `ldd`
                        of a -fsanitize binary lists; the functest build's sanitizer binary loads them, m7-sanbuildfarm1fix1)
  tools-psxcc-<sha>     the PS1 compilers bin/gcc-*/ (never bin/pcsx-redux, the BIOS)
  sub-<path>-<sha>      one per pinned submodule: `git archive` of its pinned commit (the job checks the tree id)

The portable permuter's closure is its own `tools-permuter-<sha>` (portable_permuter.py). Every ELF in a code layer needs at
most GLIBC_MAX (the farm's 2.39), checked when the layer is built and again in the job.

A built layer is cached by name: an index `index/<layer>-<fingerprint>.json` (fingerprint = sha256 over INDEX_FORMAT and each
source's archive name, resolved path, size, mtime and the executable bit the tar records; m7-toollayers1fix1) records the folder name and the full source list after library closure; a later build
whose sources and recorded libraries still stat the same reuses the folder (hard-linked from a sibling cache when needed)
without reading or hashing it again. Only a miss reads, closes, tars and hashes.
"""
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import tarfile
import tempfile

GLIBC_MAX = (2, 39)  # the farm's glibc (MJS 261209-160146-9ad78c: functest-portable libc 2.39) and Ubuntu 24.04's
# glibc's own libraries come from the job's host; everything else a bundled program loads is bundled
SYSTEM_LIBS = re.compile(r"(?:ld-linux[^/]*|libc|libm|libpthread|libdl|librt|libresolv|libutil|libmvec)\.so[.0-9]*$")
# stdlib parts the gate never uses whose native modules would pull X11/Tk/ncurses (libtinfo needs GLIBC 2.42 on this host)
STDLIB_SKIP = {"test", "idlelib", "tkinter", "turtledemo", "ensurepip", "site-packages", "__pycache__", "lib2to3"}
DYNLOAD_SKIP = re.compile(r"^(?:_tkinter|readline|_curses|_curses_panel|_test\w*|xxlimited\w*|xxsubtype|_xxtestfuzz|_ctypes_test)"
                          r"\.cpython-")
SANITIZERS = ("libasan.so", "libubsan.so")  # the runtimes `ldd` lists for configure_pc.py's -fsanitize=address,undefined binary
BINUTILS = ("as", "ld", "objcopy", "objdump", "nm", "readelf", "ar", "strip", "size")
PS1_COMPILERS = re.compile(r"gcc-[A-Za-z0-9_.-]+")
CODE_LAYERS = ("python", "venv", "binutils", "psxcc")   # build order: a library an earlier layer carries is not repeated
TAR = "layer.tar"
NAME = re.compile(r"(?:tools-[a-z]+|sub-[A-Za-z0-9_.-]+)-([0-9a-f]{64})")
TOOLS_NAME = re.compile(r"tools-([a-z]+)-([0-9a-f]{64})")
SUB_NAME = re.compile(r"sub-([A-Za-z0-9_.-]+)-([0-9a-f]{64})")
FORMAT = 1   # part of every fingerprint: a change of this module's layout is a new layer
# The cache index's own format, also in every fingerprint (not in the tar, so a cold build's bytes are unchanged): 2 records
# the executable bit, so a format-1 record (path, size, mtime only) is never found again and its layer is rebuilt once.
INDEX_FORMAT = 2


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


# --- sources ------------------------------------------------------------------------------------------------------------------
def _which(name, what="portable code"):
    found = shutil.which(name)
    if not found:
        raise ValueError(f"{what}: the preparing host has no {name}")
    return Path(found).resolve()


def python_parts(root):
    """(base interpreter, its prefix, 'X.Y', venv folder) of ROOT's .venv."""
    venv = Path(root) / ".venv"
    base = Path(os.path.realpath(venv / "bin" / "python3"))
    ver = re.fullmatch(r"python(3\.[0-9]+)", base.name)
    if not ver:
        raise ValueError(f"portable code: the venv's interpreter {base} is not a pythonX.Y binary")
    return base, base.parents[1], ver[1], venv


def sources(layer, root):
    """{archive name: host path} of LAYER's own files before library closure (portable_code's former tool_sources, split)."""
    out = {}
    if layer == "binutils":
        for name in ("ninja", "make", "git"):
            out["bin/" + name] = _which(name)
        # configure.CPP's choice: the MIPS cross cpp (the MML image has it), else the host cpp-12 (Ubuntu 26.04)
        cpp_name = next((c for c in ("mipsel-linux-gnu-cpp", "cpp-12") if shutil.which(c)), None)
        if not cpp_name:
            raise ValueError("portable code: the preparing host has neither mipsel-linux-gnu-cpp nor cpp-12 (configure.CPP)")
        cpp = shutil.which(cpp_name)
        cc1 = Path(subprocess.check_output([cpp, "-print-prog-name=cc1"], text=True).strip())
        if not cc1.is_absolute() or not cc1.is_file():
            raise ValueError(f"portable code: {cpp_name} names no cc1")
        # relocated layout: the driver finds cc1 relative to its own bindir (/usr/bin -> sys/usr/bin)
        out["sys/usr/bin/" + cpp_name] = Path(cpp).resolve()
        out["sys" + str(cc1)] = cc1.resolve()
        for name in BINUTILS:
            out["bin/mipsel-linux-gnu-" + name] = _which("mipsel-linux-gnu-" + name)
        out.update(sanitizer_runtimes())
    elif layer == "python":
        base, home, version, _venv = python_parts(root)
        out["py/bin/python3"] = base
        for lib in sorted((home / "lib").glob(f"libpython{version}.so*")):
            out["lib/" + lib.name] = lib.resolve()
        std = home / "lib" / f"python{version}"
        for path in sorted(std.rglob("*")):
            rel = path.relative_to(std)
            if (rel.parts and rel.parts[0] in STDLIB_SKIP) or "__pycache__" in rel.parts or rel.parts[0].startswith("config-"):
                continue
            if rel.parts[0] == "lib-dynload" and DYNLOAD_SKIP.match(path.name):
                continue
            if path.is_file() and not path.is_symlink() and path.suffix != ".pyc":
                out[f"py/lib/python{version}/{rel.as_posix()}"] = path.resolve()
    elif layer == "venv":
        _base, _home, version, venv = python_parts(root)
        site = venv / "lib" / f"python{version}" / "site-packages"
        for path in sorted(site.rglob("*")):
            rel = path.relative_to(site)
            if "__pycache__" in rel.parts or path.suffix == ".pyc" or not path.is_file() or path.is_symlink():
                continue
            out[f"py/lib/python{version}/site-packages/{rel.as_posix()}"] = path.resolve()
    elif layer == "psxcc":
        for d in sorted((Path(root) / "bin").iterdir()):
            if d.is_dir() and not d.is_symlink() and PS1_COMPILERS.fullmatch(d.name):
                for path in sorted(d.rglob("*")):
                    if path.is_file() and not path.is_symlink():
                        out[f"psx/{d.name}/{path.relative_to(d).as_posix()}"] = path.resolve()
        if not out:
            raise ValueError("portable code: no PS1 compiler bin/gcc-*/ on the preparing host")
    else:
        raise ValueError("unknown layer " + layer)
    return out


# --- library closure --------------------------------------------------------------------------------------------------------
def is_elf(path):
    with open(path, "rb") as f:
        return f.read(4) == b"\x7fELF"


def glibc_needed(path):
    """The highest GLIBC_2.N symbol version the ELF at PATH needs, as a tuple ((0, 0) when none or not an ELF)."""
    r = subprocess.run(["objdump", "-T", str(path)], capture_output=True, text=True)
    found = [tuple(map(int, v.split("."))) for v in re.findall(r"\bGLIBC_(2\.[0-9]+)\b", r.stdout)]
    return max(found, default=(0, 0))


def libraries(path):
    """The non-glibc shared libraries the ELF at PATH loads (ldd's resolved paths), or ValueError when one is missing."""
    r = subprocess.run(["ldd", str(path)], capture_output=True, text=True)
    out = r.stdout + r.stderr
    if "not found" in out:
        raise ValueError(f"portable code: {path}: a shared library is missing on the preparing host: {out.strip()[:300]}")
    return [Path(p) for p in re.findall(r"=>\s*(/\S+)\s+\(", out) if not SYSTEM_LIBS.search(Path(p).name)]


def soname(path):
    """The ELF's DT_SONAME (objdump -p), else its file name."""
    r = subprocess.run(["objdump", "-p", str(path)], capture_output=True, text=True)
    m = re.search(r"^\s*SONAME\s+(\S+)", r.stdout, re.M)
    return m[1] if m else Path(path).name


def sanitizer_runtimes():
    """{lib/<SONAME>: host path} of the sanitizer runtimes the preparing host's gcc links (`gcc -print-file-name=libasan.so`):
    the farm hosts may lack them, and the functest build job runs its -fsanitize binary (function discovery). Optional: no gcc,
    no runtime, or a runtime needing a newer glibc than GLIBC_MAX is left out (that build then fails as its own MJS GAP and falls
    back), so the binutils layer never fails over them (m7-sanbuildfarm1fix1, moved into the layer by m7-trynow3fix1)."""
    gcc = shutil.which("gcc")
    out = {}
    if not gcc:
        return out
    for name in SANITIZERS:
        found = subprocess.run([gcc, f"-print-file-name={name}"], capture_output=True, text=True).stdout.strip()
        path = Path(found)
        if not path.is_absolute() or not path.is_file():
            continue
        real = path.resolve()
        if glibc_needed(real) > GLIBC_MAX:
            continue
        out["lib/" + soname(real)] = real
    return out


def close_libraries(files, provided=()):
    """Add under lib/ every non-glibc library FILES' ELF files load, except the archive names in PROVIDED (an earlier layer
    carries them), and check each ELF's glibc need. Returns the highest need."""
    need = (0, 0)
    queue = [p for p in files.values() if is_elf(p)]
    seen = set()
    provided = set(provided)
    while queue:
        path = queue.pop()
        if path in seen:
            continue
        seen.add(path)
        if path.name.endswith((".o", ".a")):
            continue
        v = glibc_needed(path)
        if v > GLIBC_MAX:
            raise ValueError(f"portable code: {path} needs GLIBC_{v[0]}.{v[1]} (> {GLIBC_MAX[0]}.{GLIBC_MAX[1]}, the farm's)")
        need = max(need, v)
        for lib in libraries(path):
            real = lib.resolve()
            # numpy and friends carry their own libraries beside them (RPATH $ORIGIN): those stay where they are
            if any(real == p for p in files.values()):
                continue
            name = "lib/" + lib.name
            if name in provided:
                continue
            files.setdefault(name, real)
            queue.append(real)
    return need


# --- deterministic tar, folders ---------------------------------------------------------------------------------------------
def write_tar(dest, files, extra=()):
    """A deterministic tar (sorted, mtime 0, uid 0, mode 755/644) of FILES ({name: path}) and EXTRA ((name, bytes, mode))."""
    with tarfile.open(dest, "w", format=tarfile.PAX_FORMAT) as archive:
        items = [(n, None, p) for n, p in files.items()] + [(n, (b, m), None) for n, b, m in extra]
        for name, inline, path in sorted(items, key=lambda i: i[0]):
            if PurePosixPath(name).is_absolute() or ".." in PurePosixPath(name).parts:
                raise ValueError("portable code: escaping layer path " + name)
            member = tarfile.TarInfo(name)
            member.mtime, member.uid, member.gid, member.uname, member.gname = 0, 0, 0, "", ""
            if inline is not None:
                body, mode = inline
                member.size, member.mode = len(body), mode
                archive.addfile(member, io.BytesIO(body))
            else:
                member.size = path.stat().st_size
                member.mode = 0o755 if executable(path) else 0o644
                with open(path, "rb") as f:
                    archive.addfile(member, f)


def check_plain(folder):
    """ValueError unless FOLDER is a real folder holding exactly one regular file, layer.tar (no link, no special file)."""
    folder = Path(folder)
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError(f"layer {folder} is not a plain folder")
    names = sorted(p.name for p in folder.iterdir())
    tar = folder / TAR
    if names != [TAR] or tar.is_symlink() or not tar.is_file():
        raise ValueError(f"layer {folder} must hold exactly one regular file {TAR} (has {names}); no link or special file")
    return tar


def publish(tmp_tar, cache, prefix):
    """Move TMP_TAR (a finished tar) into CACHE/<prefix>-<its sha256>/layer.tar by rename; the folder never changes once
    complete (an existing one of that name is kept). Returns the folder."""
    digest = sha256_file(tmp_tar)
    folder = Path(cache) / f"{prefix}-{digest}"
    if folder.is_dir() and not folder.is_symlink() and (folder / TAR).is_file() \
            and (folder / TAR).stat().st_size == Path(tmp_tar).stat().st_size:
        Path(tmp_tar).unlink()
        return folder
    tmp = Path(tempfile.mkdtemp(prefix=f".{prefix}-", dir=cache))
    try:
        os.replace(tmp_tar, tmp / TAR)
        os.chmod(tmp / TAR, 0o644)
        os.chmod(tmp, 0o755)
        if folder.exists() or folder.is_symlink():
            if folder.is_symlink() or not folder.is_dir():
                folder.unlink()
            else:
                shutil.rmtree(folder)
        tmp.rename(folder)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    check_plain(folder)
    return folder


def executable(path):
    """The one executable decision: write_tar archives 0755 when True, else 0644; the cache keys on the same bit."""
    return os.access(path, os.X_OK)


def stat_list(files):
    """[name, path, size, mtime_ns, executable] per source: a permission-only change (0644 <-> 0755) keeps size and mtime
    but changes the archived member mode, so it must change the fingerprint too."""
    return sorted([name, str(path), path.stat().st_size, path.stat().st_mtime_ns, executable(path)]
                  for name, path in files.items())


def fingerprint(layer, files, provided=()):
    """Cheap identity of LAYER's sources (archive name, resolved path, size, mtime, executable bit) and of what earlier layers
    provide."""
    h = hashlib.sha256(f"{FORMAT}\0{INDEX_FORMAT}\0{layer}\0{sorted(provided)}\n".encode())
    for name, path, size, mtime, exe in stat_list(files):
        h.update(f"{name}\0{path}\0{size}\0{mtime}\0{int(exe)}\n".encode())
    return h.hexdigest()


def still_same(stats):
    """True when every recorded [name, path, size, mtime, executable] still stats the same; a record of another shape (the
    format-1 four-field one) is never the same."""
    try:
        for row in stats:
            if len(row) != 5:
                return False
            _n, p, s, m, x = row
            st = Path(p).stat()
            if st.st_size != s or st.st_mtime_ns != m or executable(p) is not x:
                return False
        return True
    except (OSError, TypeError, ValueError):
        return False


def link_folder(src, cache):
    """Hard-link SRC (a complete layer folder elsewhere) into CACHE under the same name; a copy when links fail."""
    dest = Path(cache) / Path(src).name
    if dest.is_dir() and not dest.is_symlink():
        return dest
    tmp = Path(tempfile.mkdtemp(prefix="." + Path(src).name[:40] + "-", dir=cache))
    try:
        try:
            os.link(Path(src) / TAR, tmp / TAR)
        except OSError:
            shutil.copyfile(Path(src) / TAR, tmp / TAR)
        os.chmod(tmp, 0o755)
        tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest


def cached(layer, fp, cache, search=()):
    """(folder, record) of a layer built before at fingerprint FP whose recorded sources still stat the same, found in CACHE or
    in a sibling cache under a folder SEARCH names (`SEARCH/*/index/...`: the other preparation folders at home; the folder is
    then hard-linked into CACHE), else None. Reads no layer bytes."""
    want = f"{layer}-{fp}.json"
    indexes = [Path(cache) / "index" / want]
    for where in map(Path, search):
        indexes += sorted(where.glob("*/index/" + want))
    for index in indexes:
        try:
            if index.is_symlink() or not index.is_file():
                continue
            rec = json.loads(index.read_text())
            where = index.parent.parent
            folder = where / rec["name"]
            if rec.get("index_format") != INDEX_FORMAT or not TOOLS_NAME.fullmatch(rec["name"]) \
                    or (folder / TAR).stat().st_size != rec["size"]:
                continue
            check_plain(folder)
            if not still_same(rec["sources"]):
                continue
        except (OSError, ValueError, KeyError, TypeError):
            continue
        if where != Path(cache):
            folder = link_folder(folder, cache)
            write_index(cache, layer, fp, rec)
        return folder, rec
    return None


def write_index(cache, layer, fp, rec):
    d = Path(cache) / "index"
    d.mkdir(exist_ok=True)
    fd, tmp = tempfile.mkstemp(prefix=".idx-", dir=d)
    with os.fdopen(fd, "w") as f:
        f.write(json.dumps(rec, sort_keys=True) + "\n")
    os.chmod(tmp, 0o644)
    os.replace(tmp, d / f"{layer}-{fp}.json")


def build_layer(layer, files, cache, provided=(), search=()):
    """(folder, record) of LAYER built from FILES ({archive name: host path}); a cached one when its fingerprint and sources
    still match. The record: name, size, glibc need, the archive names it carries, the stat list of every source."""
    cache = Path(cache)
    cache.mkdir(parents=True, exist_ok=True)
    fp = fingerprint(layer, files, provided)
    hit = cached(layer, fp, cache, search)
    if hit:
        return hit
    files = dict(files)
    need = close_libraries(files, provided)
    meta = json.dumps({"layer": layer, "format": FORMAT, "glibc": list(need), "files": sorted(files)}, indent=1).encode()
    fd, tmp = tempfile.mkstemp(prefix=f".{layer}-", suffix=".tar", dir=cache)
    os.close(fd)
    try:
        write_tar(Path(tmp), files, [(f"layers/{layer}.json", meta, 0o644)])
        folder = publish(tmp, cache, "tools-" + layer)
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)
    rec = {"name": folder.name, "layer": layer, "index_format": INDEX_FORMAT, "size": (folder / TAR).stat().st_size,
           "glibc": list(need),
           "names": sorted(files), "sources": stat_list(files)}
    write_index(cache, layer, fp, rec)
    return folder, rec


def code_layers(root, cache, search=()):
    """[(folder, record)] of the code half's four tool layers, in CODE_LAYERS order."""
    out, provided = [], set()
    for layer in CODE_LAYERS:
        folder, rec = build_layer(layer, sources(layer, root), cache, provided, search)
        provided |= set(rec["names"])
        out.append((folder, rec))
    return out


# --- submodules ---------------------------------------------------------------------------------------------------------------
def sub_prefix(path):
    """`sub-<path with / as -->` for a pinned submodule path (letters, digits, '_', '.' and '-' only)."""
    flat = str(path).replace("/", "--")
    if not re.fullmatch(r"[A-Za-z0-9_.][A-Za-z0-9_.-]*", flat) or ".." in PurePosixPath(str(path)).parts:
        raise ValueError(f"portable code: submodule path {path} cannot name a layer")
    return "sub-" + flat


def sub_layer(path, commit, checkout, cache):
    """The folder `sub-<path>-<sha256>` holding `git archive` of COMMIT (deterministic for one commit and git version)."""
    cache = Path(cache)
    cache.mkdir(parents=True, exist_ok=True)
    fd, tmp = tempfile.mkstemp(prefix=".sub-", suffix=".tar", dir=cache)
    try:
        with os.fdopen(fd, "wb") as f:
            subprocess.run(["git", "archive", "--format=tar", commit], cwd=checkout, stdout=f, check=True)
        return publish(tmp, cache, sub_prefix(path))
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)


# --- the job side ---------------------------------------------------------------------------------------------------------------
def layer_set(names):
    """The bytes of layers.txt (one name per line, in the given order) and its `layers-<sha256>` id (the job argv names it)."""
    for name in names:
        if not NAME.fullmatch(name):
            raise ValueError("invalid layer name " + name)
    body = "".join(n + "\n" for n in names).encode()
    return body, "layers-" + sha256(body)


def verify(folder):
    """In the job: FOLDER is plain, holds only layer.tar, and its sha256 is the name's. Returns the tar path."""
    m = NAME.fullmatch(Path(folder).name)
    if not m:
        raise ValueError(f"invalid layer name {Path(folder).name}")
    tar = check_plain(folder)
    if sha256_file(tar) != m[1]:
        raise ValueError(f"layer {Path(folder).name}: layer.tar does not match its name")
    return tar
