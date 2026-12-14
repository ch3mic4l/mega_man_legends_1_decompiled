#!/usr/bin/env python3
"""Stage a gate's code half as a real `--portable` MJS job (m7-gatefarm2): only its own folder, no /mjs path, no image.

A code half (tools/mjs/gate.py: a tip/final gate's code checks, or a commit gate's code-only `make check` parts) used to run in
the MML image through tools/mjs/code_entry.py, which `git show`s itself from /mjs/repos/mml.git and reads the snapshot from
/mjs/runs/mml-codesnap: house-only in practice (0 of 31 code halves on the farm on 2026-12-09). This module's preparation
MJS job (`prepare`, m7-gatefarm2fix1: never on the submitting host) stages three `--input`s instead, and the job (tools/mjs/portable_code_entry.sh, then portable_code_entry.py) uses nothing else:

* `code-<DIGEST>/` (per submission, named by DIGEST = sha256 of its SHA256SUMS, which lists EVERY file in it: the name is
  its content, MJS F73): `entry.sh` and `entry.py` (REV's committed tools/mjs/portable_code_entry.{sh,py}), `manifest.json`
  (REV, the command, the extra tip refs, each submodule's pinned commit and tree id, the tool closure's tar hash, the
  snapshot's folder name and SHA256SUMS digest, the base folder), `repo.bundle` (`git bundle` of REV and the tips branchclash
  compares; THIN over the base below when the manifest names one (m7-thinbundle1): `^BASE`, a few MiB; git checks every
  object id when the job fetches it).
* `code-subs-<SHA>/` (m7-thinbundle1; SHA = sha256 of its SHA256SUMS, which lists every file): `subs.json` (each pinned
  submodule's path, commit and tree id) and one `git archive` tar per pinned submodule (the job re-creates its tree and checks
  the tree id). The same for every job until a submodule pin changes, so it is content-named and reused like the base below;
  a manifest without `subs` (older revisions) has the tars in `code-<DIGEST>/`.
* `code-base-<SHA>/base.bundle` (m7-thinbundle1; SHA = sha256 of base.bundle's bytes): a full bundle of one base commit,
  base_commit()'s day-rounded integration commit, so the base changes about once a day, not per merge. Written once by
  rename and never changed; a later preparation for the same base commit hard-links an existing complete one (its hash
  checked), so MJS sends each base to the farm once (MJS F73: a `<prefix>-<64 hex>` folder is reused by its name).
* `code-tools-<SHA>/tools.tar` (cached by content; SHA = its sha256): the native tool closure. Python 3.14 (the venv's base
  interpreter, its standard library without tests/Tk/curses/readline, and the venv's site-packages), ninja, make, git, cpp-12
  or the MIPS cross cpp, configure.CPP's choice (driver and its cc1), the mipsel binutils, every shared library they load except
  glibc's own, the PS1 compilers `bin/gcc-*/` and the preparing host's gcc sanitizer runtimes (libasan, libubsan: lib/<SONAME>,
  the names `ldd` of a -fsanitize binary lists; the functest build's sanitizer binary loads them, m7-sanbuildfarm1fix1). Every ELF in it needs at most GLIBC_MAX (the farm's 2.39; checked here and
  again in the job). Nothing under bin/ but the compilers is copied (never `bin/pcsx-redux`, the BIOS).
* the verified code-only snapshot folder itself (tools/mjs/codesnap.py: its allow-list and TIM/VAG/SEQ scan keep pictures and
  audio out; LOGO is never in one), copied by MJS like any input.

Host C compilers (`gcc`/`cc` for `make pc-check` and host-compiling tests) are standard tools of the job's host: the entry
prints `MJS GAP: portable code half needs standard X` and fails when one is missing (never a PASS without the check).
"""
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[2]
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
STAGE = re.compile(r"code-([0-9a-f]{64})")
TOOLS = re.compile(r"code-tools-([0-9a-f]{64})")
BASE = re.compile(r"code-base-([0-9a-f]{64})")
SUBS = re.compile(r"code-subs-([0-9a-f]{64})")
BASE_REF = "refs/mjs-base/base"  # the one ref of a base bundle (the commit is in base.json)
SNAP = re.compile(r"[0-9a-f]{40}|split-[0-9a-f]{64}")
ENTRY_FILES = ("tools/mjs/portable_code_entry.sh", "tools/mjs/portable_code_entry.py")
LIMIT = 2 * 1024 ** 3  # the staged per-submission folder plus the tool closure (MJS refuses an input folder over 4 GiB)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def cache_dir():
    return Path(os.environ.get("MML_TMPDIR", Path.home() / ".cache/mml-tmp")) / "mjs-portable"


def glibc_needed(path):
    """The highest GLIBC_2.N symbol version the ELF at PATH needs, as a tuple ((0, 0) when none or not an ELF)."""
    r = subprocess.run(["objdump", "-T", str(path)], capture_output=True, text=True)
    found = [tuple(map(int, v.split("."))) for v in re.findall(r"\bGLIBC_(2\.[0-9]+)\b", r.stdout)]
    return max(found, default=(0, 0))


def is_elf(path):
    with open(path, "rb") as f:
        return f.read(4) == b"\x7fELF"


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
    back), so the gate's closure never fails over them."""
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


def tool_sources(root=ROOT):
    """{archive path: host path} of the closure: programs under bin/ or sys/ (gcc relocates cpp-12 by its own path), Python
    under py/, the PS1 compilers under psx/."""
    out = {}
    for name in ("ninja", "make", "git"):
        found = shutil.which(name)
        if not found:
            raise ValueError(f"portable code: the preparing host has no {name}")
        out["bin/" + name] = Path(found).resolve()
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
        found = shutil.which("mipsel-linux-gnu-" + name)
        if not found:
            raise ValueError(f"portable code: the preparing host has no mipsel-linux-gnu-{name}")
        out["bin/mipsel-linux-gnu-" + name] = Path(found).resolve()
    out.update(sanitizer_runtimes())
    venv = root / ".venv"
    base = Path(os.path.realpath(venv / "bin" / "python3"))
    home = base.parents[1]
    ver = re.fullmatch(r"python(3\.[0-9]+)", base.name)
    if not ver:
        raise ValueError(f"portable code: the venv's interpreter {base} is not a pythonX.Y binary")
    version = ver[1]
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
            out[f"py/lib/python{version}/{rel.as_posix()}"] = path
    site = venv / "lib" / f"python{version}" / "site-packages"
    for path in sorted(site.rglob("*")):
        rel = path.relative_to(site)
        if "__pycache__" in rel.parts or path.suffix == ".pyc" or not path.is_file() or path.is_symlink():
            continue
        out[f"py/lib/python{version}/site-packages/{rel.as_posix()}"] = path
    for d in sorted((root / "bin").iterdir()):
        if d.is_dir() and not d.is_symlink() and PS1_COMPILERS.fullmatch(d.name):
            for path in sorted(d.rglob("*")):
                if path.is_file() and not path.is_symlink():
                    out[f"psx/{d.name}/{path.relative_to(d).as_posix()}"] = path
    return out


def close_libraries(files):
    """Add every non-glibc library the closure's ELF files load (under lib/), and check each ELF's glibc need."""
    need = (0, 0)
    queue = [p for p in files.values() if is_elf(p)]
    seen = set()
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
            files.setdefault("lib/" + lib.name, real)
            queue.append(real)
    return need


def fingerprint(files):
    """Cheap identity of the closure's sources (path, size, mtime), to reuse a cached tools.tar without re-reading it."""
    h = hashlib.sha256()
    for name, path in sorted(files.items()):
        st = path.stat()
        h.update(f"{name}\0{path}\0{st.st_size}\0{st.st_mtime_ns}\n".encode())
    return h.hexdigest()


def write_tar(dest, files, extra=()):
    """A deterministic tar (sorted, mtime 0, uid 0, mode 755/644) of FILES ({name: path}) and EXTRA ((name, bytes, mode))."""
    with tarfile.open(dest, "w", format=tarfile.PAX_FORMAT) as archive:
        items = [(n, None, p) for n, p in files.items()] + [(n, (b, m), None) for n, b, m in extra]
        for name, inline, path in sorted(items, key=lambda i: i[0]):
            if PurePosixPath(name).is_absolute() or ".." in PurePosixPath(name).parts:
                raise ValueError("portable code: escaping closure path " + name)
            member = tarfile.TarInfo(name)
            member.mtime, member.uid, member.gid, member.uname, member.gname = 0, 0, 0, "", ""
            if inline is not None:
                body, mode = inline
                member.size, member.mode = len(body), mode
                archive.addfile(member, io.BytesIO(body))
            else:
                member.size = path.stat().st_size
                member.mode = 0o755 if os.access(path, os.X_OK) else 0o644
                with open(path, "rb") as f:
                    archive.addfile(member, f)


def tool_closure(root=ROOT, cache=None, share=None):
    """(folder `code-tools-<sha>`, sha, glibc need): the cached closure, built once per change of its sources. SHARE (the
    preparation base, at home): an identical closure another key folder holds is hard-linked BEFORE the folder gets its
    name, so a complete `code-tools-<sha>` is never rewritten (m7-thinbundle1, MJS F73)."""
    cache = cache_dir() if cache is None else Path(cache)
    cache.mkdir(parents=True, exist_ok=True)
    files = tool_sources(root)
    index = cache / ("code-tools-index-" + fingerprint(files) + ".json")
    if index.is_file() and not index.is_symlink():
        rec = json.loads(index.read_text())
        folder = cache / ("code-tools-" + rec["sha256"])
        if (folder / "tools.tar").is_file() and (folder / "tools.tar").stat().st_size == rec["size"]:
            return folder, rec["sha256"], tuple(rec["glibc"])
    need = close_libraries(files)
    meta = json.dumps({"glibc": list(need), "files": sorted(files)}, indent=1).encode()
    tmp = Path(tempfile.mkdtemp(prefix=".code-tools-", dir=cache))
    try:
        write_tar(tmp / "tools.tar", files, [("closure.json", meta, 0o644)])
        digest = sha256_file(tmp / "tools.tar")
        folder = cache / ("code-tools-" + digest)
        if not folder.exists():
            if share is not None:
                share_tools(tmp, digest, share)
            os.chmod(tmp, 0o755)
            tmp.rename(folder)
        size = (folder / "tools.tar").stat().st_size
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    atomic_write(index, (json.dumps({"sha256": digest, "size": size, "glibc": list(need)}) + "\n").encode())
    return folder, digest, need


def atomic_write(path, data):
    """Write DATA to PATH by a temporary sibling and a rename (two preparation jobs may share the folder)."""
    fd, tmp = tempfile.mkstemp(prefix="." + path.name + "-", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(data)
        os.chmod(tmp, 0o644)
        os.replace(tmp, path)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def git(*args, cwd=ROOT, **kw):
    return subprocess.check_output(["git", *map(str, args)], cwd=cwd, **kw)


def pinned_submodules(root, rev, prefix=PurePosixPath()):
    """[(path, commit, tree, checkout)] of every pinned submodule at REV, nested ones too (initialized checkouts only)."""
    out = []
    for line in git("ls-tree", "-r", rev, cwd=root, text=True).splitlines():
        meta, path = line.split("\t", 1)
        mode, _kind, sha = meta.split()
        if mode != "160000":
            continue
        checkout = Path(root) / path
        if not (checkout / ".git").exists():
            raise ValueError(f"portable code: initialize pinned submodule first: {prefix / path}")
        tree = git("rev-parse", sha + "^{tree}", cwd=checkout, text=True).strip()
        out.append((str(prefix / path), sha, tree, checkout))
        out += pinned_submodules(checkout, sha, prefix / path)
    return out


def check_layout(shas, root=ROOT):
    """Check REV unconditionally and the independent tips. A comparison ancestor is already in their history."""
    rev, *refs = shas
    tips = git("merge-base", "--independent", rev, *refs, cwd=root, text=True).splitlines() if refs else []
    for sha in dict.fromkeys([rev, *tips]):
        subprocess.run([sys.executable, str(root / "tools/check_hygiene.py"), "--pre-push"], cwd=root,
                       input=f"{sha} {sha} refs/heads/mjs-portable {sha}\n", text=True, check=True)


def base_commit(sha, root=ROOT, integration=None):
    """The thin bundle's base for REV SHA (m7-thinbundle1), or None (then the bundle is full, as before). The rule: M = the
    merge-base of SHA and the integration branch; the base is the newest commit on M's first-parent chain committed before
    00:00 UTC of M's own committer day. Every REV whose merge-base was committed on one UTC day gets the same base, so a new
    base (one full-history upload to the farm) appears about once a day, not per merge; the thin part is that day's merges
    plus the lane's own commits. Cheap git only (the host runs it at submit time; the preparation job checks it)."""
    try:
        if integration is None:
            tools = str(Path(__file__).resolve().parents[1])
            if tools not in sys.path:
                sys.path.append(tools)
            from branches import integration_branch
            integration = integration_branch()
        merge = git("merge-base", sha, "refs/heads/" + integration, cwd=root, text=True,
                    stderr=subprocess.DEVNULL).strip()
        when = int(git("show", "-s", "--format=%ct", merge, cwd=root, text=True, stderr=subprocess.DEVNULL).strip())
        base = git("rev-list", "-1", "--first-parent", f"--before=@{when - when % 86400 - 1}", merge, cwd=root, text=True,
                   stderr=subprocess.DEVNULL).strip()
    except (OSError, ValueError, ImportError, subprocess.CalledProcessError):
        return None
    if not re.fullmatch(r"[0-9a-f]{40}", base) or base == sha:
        return None
    return base


def base_meta(folder, commit):
    """FOLDER's base.json when FOLDER looks like a complete base of COMMIT by its metadata alone (name, base.json, the bundle's
    size, SHA256SUMS present; nothing hashed: the host's lightweight check, m7-thinbundle1fix1), else None."""
    folder = Path(folder)
    m = BASE.fullmatch(folder.name)
    try:
        if not m or folder.is_symlink() or not folder.is_dir() or not (folder / "SHA256SUMS").is_file():
            return None
        rec = json.loads((folder / "base.json").read_text())
        bundle = folder / "base.bundle"
        if (not isinstance(rec, dict) or rec.get("commit") != commit or rec.get("sha256") != m[1] or bundle.is_symlink()
                or not bundle.is_file() or bundle.stat().st_size != rec.get("size")):
            return None
    except (OSError, ValueError):
        return None
    return rec


def pointer_path(commit, base=None):
    """The canonical-base pointer of base COMMIT on the submitting host: PREP_BASE/bases/<commit>.json (never named in a job)."""
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("portable code: invalid base commit " + commit)
    return (prep_base() if base is None else Path(base)) / "bases" / (commit + ".json")


def publish_base(commit, folder, base=None):
    """Pin FOLDER (a complete base of COMMIT under the preparation base, by base_meta) as COMMIT's canonical base, unless one is
    pinned already: the pointer is created by a hard link of a finished temporary file (fails when it exists), so the first
    publication wins and every later one gets the pinned folder back. A pinned folder that is gone or incomplete is replaced.
    Returns the canonical folder, or None when nothing valid is pinned (FOLDER not a base of COMMIT)."""
    prep = (prep_base() if base is None else Path(base)).resolve()
    pointer = pointer_path(commit, prep)
    for _ in range(3):
        try:
            rec = json.loads(pointer.read_text())
            pinned = prep / rec["folder"]
            if isinstance(rec, dict) and rec.get("commit") == commit and base_meta(pinned, commit):
                return pinned
            stale = True
        except FileNotFoundError:
            stale = False
        except (OSError, ValueError, KeyError, TypeError):
            stale = True
        folder = Path(folder)
        try:
            rel = folder.resolve().relative_to(prep)
        except (OSError, ValueError):
            return None
        if len(rel.parts) != 2 or not KEY.fullmatch(rel.parts[0]) or not base_meta(folder, commit):
            return None
        body = (json.dumps({"commit": commit, "folder": str(rel)}, sort_keys=True) + "\n").encode()
        pointer.parent.mkdir(parents=True, exist_ok=True)
        fd, tmp = tempfile.mkstemp(prefix=".base-", dir=pointer.parent)
        try:
            os.write(fd, body)
            os.close(fd)
            os.chmod(tmp, 0o644)
            if stale:
                os.replace(tmp, pointer)
            else:
                try:
                    os.link(tmp, pointer)
                except FileExistsError:
                    continue
        finally:
            if os.path.exists(tmp):
                os.unlink(tmp)
    return None


def canonical_base(commit, base=None):
    """On the submitting host (m7-thinbundle1fix1, review finding 1): COMMIT's ONE canonical base folder under the preparation
    base, from lightweight metadata only: the pinned one (publish_base), else the oldest complete `<key>/code-base-*` of that
    commit (base.json's mtime, then the name), which is pinned now. None: no base yet (the preparation bundles one; its
    finisher pins it). The preparation job gets the folder on its command line (`--base-from`): MJS mirrors exactly that
    folder to the farm, where the job cannot scan sibling key folders."""
    prep = (prep_base() if base is None else Path(base))
    if not prep.is_dir():
        return None
    pointer = pointer_path(commit, prep)
    try:
        rec = json.loads(pointer.read_text())
        if isinstance(rec, dict) and rec.get("commit") == commit and base_meta(prep.resolve() / rec["folder"], commit):
            return prep.resolve() / rec["folder"]
    except (OSError, ValueError, KeyError, TypeError):
        pass
    found = []
    for meta in prep.glob("mml-codeprep-*/code-base-*/base.json"):
        if KEY.fullmatch(meta.parent.parent.name) and base_meta(meta.parent, commit):
            try:
                found.append((meta.stat().st_mtime_ns, meta.parent.name, meta.parent))
            except OSError:
                continue
    if not found:
        return None
    return publish_base(commit, min(found)[2], prep)


def base_folder(commit, cache, share=None, root=ROOT, known=None):
    """The content-named folder `code-base-<sha256 of base.bundle>/` (base.bundle, base.json, SHA256SUMS) for base COMMIT in
    CACHE: an existing complete one in CACHE as is (untouched); else KNOWN, the canonical folder the host named
    (`--base-from`, m7-thinbundle1fix1; hashed here and linked or copied in; missing or wrong is an error, never a fresh
    bundle); else one SHARE's key folders hold for the same commit (its bundle's sha256 checked against its name), hard-linked
    (copied if links fail) into a temporary folder renamed into place; else a new `git bundle` of COMMIT. Written by rename
    only, never changed once complete (MJS F73)."""
    cache = Path(cache)
    seen = sorted(cache.glob("code-base-*/base.json"))
    if known is not None:
        known = Path(known)
        if not any(p.parent.name == known.name for p in seen):
            bad = ValueError(f"portable code: named base {known} is missing or not a complete base of {commit}")
            if not base_meta(known, commit):
                raise bad
            sums = {n: h for h, _, n in (ln.partition("  ") for ln in (known / "SHA256SUMS").read_text().splitlines())}
            # the bundle's hash is the folder's name (and base.json's); every listed file must hash as listed
            if set(sums) != {"base.bundle", "base.json"} or sums["base.bundle"] != BASE.fullmatch(known.name)[1] \
                    or any(sha256_file(known / n) != h for n, h in sums.items()):
                raise bad
            return link_folder(known, cache)
    elif share is not None:
        seen += sorted(p for p in Path(share).glob("*/code-base-*/base.json") if p.parent.parent != cache)
    for meta in seen:
        folder, m = meta.parent, BASE.fullmatch(meta.parent.name)
        try:
            rec = json.loads(meta.read_text())
        except (OSError, ValueError):
            continue
        bundle = folder / "base.bundle"
        if (not m or folder.is_symlink() or not isinstance(rec, dict) or rec.get("commit") != commit
                or rec.get("sha256") != m[1] or not bundle.is_file() or bundle.stat().st_size != rec.get("size")):
            continue
        if folder.parent == cache:
            return folder
        dest = cache / folder.name
        if dest.exists():
            return dest
        if sha256_file(bundle) != m[1]:
            continue
        tmp = Path(tempfile.mkdtemp(prefix=".code-base-", dir=cache))
        try:
            for name in ("base.bundle", "base.json", "SHA256SUMS"):
                try:
                    os.link(folder / name, tmp / name)
                except OSError:
                    shutil.copy2(folder / name, tmp / name)
            os.chmod(tmp, 0o755)
            tmp.rename(dest)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        return dest
    tmp = Path(tempfile.mkdtemp(prefix=".code-base-", dir=cache))
    try:
        git("update-ref", BASE_REF, commit, cwd=root)
        try:
            subprocess.run(["git", "bundle", "create", "-q", str(tmp / "base.bundle"), BASE_REF], cwd=root, check=True)
        finally:
            subprocess.run(["git", "update-ref", "-d", BASE_REF], cwd=root, stderr=subprocess.DEVNULL)
        digest = sha256_file(tmp / "base.bundle")
        meta = (json.dumps({"commit": commit, "ref": BASE_REF, "sha256": digest,
                            "size": (tmp / "base.bundle").stat().st_size}, sort_keys=True) + "\n").encode()
        (tmp / "base.json").write_bytes(meta)
        (tmp / "SHA256SUMS").write_bytes(f"{sha256(meta)}  base.json\n{digest}  base.bundle\n".encode())
        dest = cache / ("code-base-" + digest)
        if not dest.exists():  # an existing folder of that name holds these very bytes: keep it as it is
            os.chmod(tmp, 0o755)
            tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest


def complete_sums(folder, pattern, verify=False):
    """True when FOLDER (named by PATTERN's sha256 of its SHA256SUMS) is complete: SHA256SUMS hashes to its name and lists only
    present files; VERIFY also hashes every listed file (a folder another key folder holds, before it is linked)."""
    m, sums = pattern.fullmatch(folder.name), folder / "SHA256SUMS"
    if not m or folder.is_symlink() or not sums.is_file() or sha256(sums.read_bytes()) != m[1]:
        return False
    for line in sums.read_text().splitlines():
        want, _, name = line.partition("  ")
        if not (folder / name).is_file() or (verify and sha256_file(folder / name) != want):
            return False
    return True


def link_folder(folder, cache):
    """CACHE/<FOLDER's name>: FOLDER's files hard-linked (copied if links fail) into a temporary folder renamed into place."""
    dest = cache / folder.name
    if dest.exists():
        return dest
    tmp = Path(tempfile.mkdtemp(prefix="." + folder.name[:10], dir=cache))
    try:
        for f in folder.iterdir():
            try:
                os.link(f, tmp / f.name)
            except OSError:
                shutil.copy2(f, tmp / f.name)
        os.chmod(tmp, 0o755)
        tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest


def subs_folder(subs, cache, share=None):
    """The content-named folder `code-subs-<sha256 of SHA256SUMS>/` (subs.json, one `git archive` tar per pinned submodule) for
    SUBS (pinned_submodules()) in CACHE: an existing complete one with the same subs.json as is; else one SHARE's key folders
    hold (every file's hash checked), linked; else new tars. Never changed once complete (MJS F73). None without submodules."""
    if not subs:
        return None
    cache = Path(cache)
    meta = (json.dumps([{"path": p, "commit": c, "tree": t} for p, c, t, _ in subs], sort_keys=True) + "\n").encode()
    seen = sorted(cache.glob("code-subs-*/subs.json"))
    if share is not None:
        seen += sorted(p for p in Path(share).glob("*/code-subs-*/subs.json") if p.parent.parent != cache)
    for found in seen:
        folder = found.parent
        try:
            same = found.read_bytes() == meta
        except OSError:
            continue
        if same and folder.parent == cache and complete_sums(folder, SUBS):
            return folder
        if same and complete_sums(folder, SUBS, verify=True):
            return link_folder(folder, cache)
    tmp = Path(tempfile.mkdtemp(prefix=".code-subs-", dir=cache))
    try:
        (tmp / "subs.json").write_bytes(meta)
        for path, commit, _tree, checkout in subs:
            with open(tmp / ("sub-" + path.replace("/", "--") + ".tar"), "wb") as f:
                subprocess.run(["git", "archive", "--format=tar", commit], cwd=checkout, stdout=f, check=True)
        sums = "".join(f"{sha256_file(p)}  {p.name}\n" for p in sorted(tmp.iterdir())).encode()
        (tmp / "SHA256SUMS").write_bytes(sums)
        dest = cache / ("code-subs-" + sha256(sums))
        if not dest.exists():  # an existing folder of that name holds these very bytes: keep it as it is
            os.chmod(tmp, 0o755)
            tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest


def complete_stage(folder):
    """True when FOLDER is a complete per-submission folder: its SHA256SUMS hashes to its name and lists only present files."""
    m, sums = STAGE.fullmatch(folder.name), folder / "SHA256SUMS"
    if not m or folder.is_symlink() or not sums.is_file() or sha256(sums.read_bytes()) != m[1]:
        return False
    return all((folder / line.split("  ", 1)[1]).is_file() for line in sums.read_text().splitlines() if "  " in line)


def stage(sha, command, snapshot, snap_digest, snap_kind, refs=(), root=ROOT, cache=None, base=None, share=None,
          base_from=None):
    """(staged folder, DIGEST, tools folder, tools sha): the per-submission folder for a code half of COMMAND at SHA. BASE
    (a strict ancestor of SHA; base_commit()) makes repo.bundle thin over `code-base-<sha>/` (base_folder(), in CACHE beside
    it; its name is in the manifest). BASE_FROM: the canonical base folder the host named (base_folder's KNOWN). SHARE: the
    preparation base whose key folders may hold an identical closure or base.
    DIGEST hashes SHA256SUMS, which lists every file of the folder, so the folder's name is its content (MJS F73); an
    existing complete folder of that name is never rewritten."""
    if not re.fullmatch(r"[0-9a-f]{40}", sha) or not SNAP.fullmatch(Path(snapshot).name):
        raise ValueError("portable code: expected a full revision and a snapshot folder")
    refs = sorted(dict.fromkeys(r for r in refs if r != sha))
    if any(not re.fullmatch(r"[0-9a-f]{40}", r) for r in refs):
        raise ValueError("portable code: --code-ref takes full SHAs")
    cache = cache_dir() if cache is None else Path(cache)
    if base is not None and (not re.fullmatch(r"[0-9a-f]{40}", base) or base == sha or subprocess.run(
            ["git", "merge-base", "--is-ancestor", base, sha], cwd=root, stderr=subprocess.DEVNULL).returncode):
        raise ValueError(f"portable code: base {base} is not a strict ancestor of {sha}")
    tools, tools_sha, need = tool_closure(root, cache, share)
    subs = pinned_submodules(root, sha)
    check_layout([sha, *refs], root)
    based = base_folder(base, cache, share, root, known=base_from) if base is not None else None
    subbed = subs_folder(subs, cache, share)
    entry = {name: git("show", f"{sha}:{name}", cwd=root) for name in ENTRY_FILES}
    manifest = {"format": 1, "rev": sha, "refs": refs, "command": list(command),
                "submodules": [{"path": p, "commit": c, "tree": t} for p, c, t, _ in subs],
                "tools": {"sha256": tools_sha, "folder": tools.name, "glibc": list(need)},
                "snapshot": {"folder": Path(snapshot).name, "digest": snap_digest, "kind": snap_kind},
                "entry": {name: sha256(body) for name, body in entry.items()}}
    if based is not None:
        # "bundle_sha256", never "sha256": portable_code_entry.sh reads the manifest's first "sha256" line as the closure's
        manifest["base"] = {"folder": based.name, "commit": base, "bundle_sha256": BASE.fullmatch(based.name)[1]}
    if subbed is not None:
        manifest["subs"] = {"folder": subbed.name}
    mbytes = (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode()
    small = {"manifest.json": mbytes, "entry.sh": entry[ENTRY_FILES[0]], "entry.py": entry[ENTRY_FILES[1]]}
    for old in sorted(cache.glob("code-*")):  # the same submission again (same key, same job): its complete folder as is
        if complete_stage(old) and (old / "manifest.json").read_bytes() == mbytes:
            return old, STAGE.fullmatch(old.name)[1], tools, tools_sha
    tmp = Path(tempfile.mkdtemp(prefix=".code-", dir=cache))
    try:
        for name, body in small.items():
            (tmp / name).write_bytes(body)
        heads = [sha, *refs]
        # `git bundle create` takes rev-list arguments; temporary refs name the tips (a bare SHA gives no ref in the bundle)
        tag = "refs/mjs-portable/" + sha256(mbytes)[:16]
        try:
            for i, h in enumerate(heads):
                git("update-ref", f"{tag}/{i}", h, cwd=root)
            # thin: only what BASE lacks (a tip that BASE already holds drops out of the heads; its commit comes with BASE)
            subprocess.run(["git", "bundle", "create", "-q", str(tmp / "repo.bundle"),
                            *[f"{tag}/{i}" for i in range(len(heads))], *(["^" + base] if based is not None else [])],
                           cwd=root, check=True)
        finally:
            for i in range(len(heads)):
                subprocess.run(["git", "update-ref", "-d", f"{tag}/{i}"], cwd=root, stderr=subprocess.DEVNULL)
        total = sum(p.stat().st_size for p in tmp.iterdir()) + (tools / "tools.tar").stat().st_size \
            + sum(total_size(f) for f in (based, subbed) if f is not None)
        if total > LIMIT:
            raise ValueError(f"portable code: staged inputs of {total} bytes exceed {LIMIT}")
        sums = "".join(f"{sha256_file(p)}  {p.name}\n" for p in sorted(tmp.iterdir())).encode()
        (tmp / "SHA256SUMS").write_bytes(sums)
        digest = sha256(sums)
        dest = cache / ("code-" + digest)
        if not dest.exists():  # an existing folder of that name holds these very bytes: keep it as it is
            os.chmod(tmp, 0o755)
            tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest, digest, tools, tools_sha


def job_argv(staged, digest, tools, snapshot, command):
    """The job's command: names only its own inputs (by base name; MJS copies each into the job's folder)."""
    return ["sh", f"{Path(staged).name}/entry.sh", Path(staged).name, digest, Path(tools).name, Path(snapshot).name,
            *command]


def parse_argv(argv):
    """(staged name, DIGEST, tools name, snapshot name, command) when ARGV has job_argv's shape, else None."""
    if (not isinstance(argv, list) or len(argv) < 7 or not all(isinstance(a, str) for a in argv) or argv[0] != "sh"):
        return None
    m = STAGE.fullmatch(argv[2])
    if not m or m[1] != argv[3] or argv[1] != argv[2] + "/entry.sh" or not TOOLS.fullmatch(argv[4]) \
            or not SNAP.fullmatch(argv[5]):
        return None
    return argv[2], argv[3], argv[4], argv[5], argv[6:]


# --- the preparation job (m7-gatefarm2fix1, review finding 1: no staging, closure scan or hygiene check on the submitting host) ---
# run.py submits `portable_code.py prepare` as ONE code-only MJS job at the committed revision (tools/mjs/code_entry.py: REV's
# checkout with its pinned submodules, the image's tools, the PS1 compilers, no disc), keyed by prep_key: the same revision, tips,
# command, snapshot and image are a key hit (MJS returns the finished job), never a second run. The job runs the publication
# guard's tip layout rule (check_layout), builds the tool closure and writes the per-submission folder and its record, all in
# its own per-key folder PREP_BASE/<key>/ (m7-prepfarm1): record.json, code-<DIGEST>/, code-tools-<SHA>/. It never submits a job.
# The host creates that folder empty before it submits (MJS mirrors the nearest EXISTING folder of a path a command names: a missing
# one would fall back to the whole PREP_BASE, over the farm's 4 GB per-job limit, and keep the job home) and names it on the
# command line (--out): on the farm a job may write only the /mjs/runs/<folder>/<subfolder> paths its command names. The host
# waits on it, then collect() reads only that record and the names and sizes of what it lists (a missing or mismatched artifact is
# an `MJS GAP:` failure, nothing submitted). Format 1's shared layout (PREP_BASE/prep/<key>.json and shared code-* folders) is
# never read: PREP_FORMAT is part of the key, so every format-2 submission is a new key.
PREP_BASE = Path("/mjs/runs/mml-codeprep")
PREP_FORMAT = 3  # 3: the thin bundle's base commit is part of the key and the record (m7-thinbundle1)
RECORD = "record.json"
KEY = re.compile(r"mml-codeprep-[0-9a-f]{12}-[0-9a-f]{20}")


class PrepGap(Exception):
    """The preparation job's result is missing or does not match the submission (the message is the `MJS GAP:` line)."""


def prep_base():
    return Path(os.environ.get("MML_CODEPREP_DIR") or PREP_BASE)


def norm_refs(sha, refs):
    return sorted(dict.fromkeys(r for r in refs if r != sha))


def prep_key(sha, refs, command, snapshot, snap_digest, image, base=None, base_from=None):
    """The preparation job's MJS --key: REV, the tips, the command, the snapshot, the image (whose tools form the closure),
    the thin bundle's base commit (None: a full bundle) and the canonical base folder named to the job (`--base-from`, None:
    none; m7-thinbundle1fix1): MJS refuses a known key with another command, and that folder is part of the command."""
    body = json.dumps([PREP_FORMAT, sha, norm_refs(sha, refs), list(command), Path(snapshot).name, snap_digest, image, base,
                       str(base_from) if base_from else None])
    return f"mml-codeprep-{sha[:12]}-{sha256(body.encode())[:20]}"


def out_dir(key, base=None):
    """The preparation job's own output folder: BASE/<key> (the only place under /mjs/runs it writes)."""
    if not KEY.fullmatch(key):
        raise ValueError("portable code: invalid preparation key " + key)
    return (prep_base() if base is None else Path(base)) / key


def prep_command(key, sha, refs, snapshot, snap_digest, snap_kind, command, base=None, base_rev=None, base_from=None):
    """The command the preparation job runs in REV's checkout (code_entry.py's cwd); it names its output folder (--out).
    BASE is the preparation base folder; BASE_REV the thin bundle's base commit (--base; none: a full bundle); BASE_FROM the
    canonical base folder of BASE_REV (canonical_base(), m7-thinbundle1fix1): named on the command line so that MJS mirrors
    exactly that folder to the farm (`--base-from`; none: the job bundles the base itself)."""
    return [".venv/bin/python", "tools/mjs/portable_code.py", "prepare", "--key", key, "--out", str(out_dir(key, base)),
            "--rev", sha, *(("--base", base_rev) if base_rev else ()),
            *(("--base-from", str(base_from)) if base_rev and base_from else ()),
            *(a for r in norm_refs(sha, refs) for a in ("--ref", r)), "--snapshot", str(snapshot),
            "--snap-digest", snap_digest, "--snap-kind", snap_kind, "--", *command]


def record_path(key, base=None):
    return out_dir(key, base) / RECORD


def prepare(key, sha, refs, command, snapshot, snap_digest, snap_kind, out, root=ROOT, base=None, base_from=None):
    """In the preparation job: fetch the tips, stage (layout rule, closure, bundle, submodule archives) inside OUT (the
    folder the host created and named on the command line) and write the record there; nothing is written anywhere else.
    Safe to rerun: every output is content-named and written by rename. BASE_FROM (`--base-from`): the canonical base folder
    the host named; it is checked and linked or copied in (stage -> base_folder), never bundled again."""
    out = Path(out)
    if not KEY.fullmatch(key) or out.name != key:
        raise ValueError("portable code: invalid preparation key or output folder " + f"{key} {out}")
    if out.is_symlink() or not out.is_dir():
        raise ValueError(f"portable code: output folder {out} missing (the submitting host creates it before the job)")
    refs = norm_refs(sha, refs)
    for r in refs:
        if subprocess.run(["git", "cat-file", "-e", r + "^{commit}"], cwd=root, stderr=subprocess.DEVNULL).returncode:
            git("fetch", "-q", "origin", r, cwd=root)
    staged, digest, tools, tools_sha = stage(sha, command, snapshot, snap_digest, snap_kind, refs, root, out, base=base,
                                             share=out.parent, base_from=base_from)
    manifest = json.loads((staged / "manifest.json").read_text())
    based = manifest.get("base") if base is not None else None
    if base is not None and (not isinstance(based, dict) or based.get("commit") != base):
        raise ValueError(f"portable code: staged manifest names no base folder for {base}")
    record = {"format": PREP_FORMAT, "key": key, "rev": sha, "refs": refs, "command": list(command),
              "snapshot": Path(snapshot).name, "staged": staged.name, "digest": digest, "tools": tools.name,
              "tools_sha256": tools_sha, "tools_size": (tools / "tools.tar").stat().st_size, "staged_size": total_size(staged),
              "base": based["folder"] if based else None, "base_commit": base,
              "base_size": total_size(out / based["folder"]) if based else 0}
    subbed = manifest.get("subs")
    record.update(subs=subbed["folder"] if subbed else None, subs_size=total_size(out / subbed["folder"]) if subbed else 0)
    atomic_write(out / RECORD, (json.dumps(record, sort_keys=True, indent=1) + "\n").encode())
    print(f"portable-code-prep: key={key} staged={staged.name} tools={tools.name} base={record['base']} "
          f"subs={record['subs']} bytes={record['staged_size'] + record['tools_size'] + record['base_size'] + record['subs_size']} "
          f"uncached={record['staged_size']}", flush=True)
    return record


def share_tools(tools, tools_sha, base):
    """Disk only (the closure is rebuilt per job anyway: its index fingerprint names the job's own clone paths): where BASE is
    readable (at home), replace TOOLS/tools.tar by a hard link to an identical closure another preparation left there (its
    sha256 checked here). The link is made inside TOOLS; nothing outside it is written. Any failure keeps the job's own copy.
    tool_closure() calls it on its temporary folder, before the rename gives the folder its content name (MJS F73: a complete
    `code-tools-<sha>` never changes)."""
    tar = Path(tools) / "tools.tar"
    try:
        mine = tar.stat()
        for other in sorted(Path(base).glob(f"*/code-tools-{tools_sha}/tools.tar")) + [Path(base) / tools.name / "tools.tar"]:
            st = other.stat() if other.is_file() and not other.is_symlink() else None
            if st is None or st.st_ino == mine.st_ino or st.st_size != mine.st_size or sha256_file(other) != tools_sha:
                continue
            tmp = tar.with_name(".tools.tar-link")
            if tmp.exists():
                tmp.unlink()
            os.link(other, tmp)
            os.replace(tmp, tar)
            return other
    except OSError:
        pass
    return None


def collect(key, sha, refs, command, snapshot, base=None):
    """On the host, after the preparation job ended: (staged folder, DIGEST, tools folder, record), or PrepGap. Reads the record,
    the per-submission SHA256SUMS (a few hundred bytes) and file names and sizes; nothing is built, hashed in bulk or checked."""
    gap = f"MJS GAP: portable code preparation {key}: "
    out = out_dir(key, base)
    path = out / RECORD
    if out.is_symlink() or not path.is_file() or path.is_symlink():
        raise PrepGap(gap + f"its record {path} is missing (the preparation job wrote none); nothing submitted")
    try:
        rec = json.loads(path.read_text())
    except ValueError:
        raise PrepGap(gap + f"its record {path} is not JSON; nothing submitted") from None
    want = {"format": PREP_FORMAT, "key": key, "rev": sha, "refs": norm_refs(sha, refs), "command": list(command),
            "snapshot": Path(snapshot).name}
    if not isinstance(rec, dict) or any(rec.get(k) != v for k, v in want.items()):
        raise PrepGap(gap + "its record is for another submission (revision, tips, command or snapshot); nothing submitted")
    digest, tools_sha = rec.get("digest"), rec.get("tools_sha256")
    if not (isinstance(digest, str) and isinstance(tools_sha, str) and rec.get("staged") == "code-" + digest
            and STAGE.fullmatch(rec["staged"]) and rec.get("tools") == "code-tools-" + tools_sha and TOOLS.fullmatch(rec["tools"])):
        raise PrepGap(gap + "its record names no valid staged folder or tool closure; nothing submitted")
    staged, tools = out / rec["staged"], out / rec["tools"]
    sums = staged / "SHA256SUMS"
    if staged.is_symlink() or not sums.is_file() or sha256(sums.read_bytes()) != digest:
        raise PrepGap(gap + f"staged folder {staged} is missing or does not match its DIGEST; nothing submitted")
    if not (staged / "repo.bundle").is_file() or not (staged / "manifest.json").is_file():
        raise PrepGap(gap + f"staged folder {staged} lacks repo.bundle or manifest.json; nothing submitted")
    tar = tools / "tools.tar"
    if tools.is_symlink() or not tar.is_file() or tar.stat().st_size != rec.get("tools_size"):
        raise PrepGap(gap + f"tool closure {tar} is missing or not the size the job recorded; nothing submitted")
    if rec.get("base") is not None:
        based = out / str(rec["base"])
        if (not BASE.fullmatch(str(rec["base"])) or not re.fullmatch(r"[0-9a-f]{40}", str(rec.get("base_commit")))
                or based.is_symlink() or not (based / "base.bundle").is_file() or not (based / "base.json").is_file()
                or total_size(based) != rec.get("base_size")):
            raise PrepGap(gap + f"thin bundle base {based} is missing or not the size the job recorded; nothing submitted")
    if rec.get("subs") is not None:
        subbed = out / str(rec["subs"])
        if (not SUBS.fullmatch(str(rec["subs"])) or subbed.is_symlink() or not (subbed / "SHA256SUMS").is_file()
                or sha256((subbed / "SHA256SUMS").read_bytes()) != SUBS.fullmatch(rec["subs"])[1]
                or total_size(subbed) != rec.get("subs_size")):
            raise PrepGap(gap + f"submodule archives {subbed} are missing or not what the job recorded; nothing submitted")
    return staged, digest, tools, rec


def extra_inputs(staged, rec):
    """The content-named inputs beside STAGED a collected record names besides the closure: the thin bundle's base folder and
    the submodule archive folder (each absent in an older layout)."""
    return [Path(staged).parent / rec[k] for k in ("base", "subs") if rec.get(k)]


def rebase_stage(staged, won, commit):
    """(stage folder, DIGEST) of STAGED with its manifest naming WON, the canonical base folder of base COMMIT that
    publish_base() returned (m7-thinbundle1fix2, review finding 1). Two preparations submitted before COMMIT had a canonical
    base each bundle it themselves (other bytes on another host); the later finisher must not send its own base too. Its thin
    repo.bundle needs only COMMIT's objects, which every base bundle of COMMIT holds, so only manifest.json changes: a NEW
    content-named folder beside STAGED (the other files hard-linked, copied if links fail; SHA256SUMS reuses their listed
    hashes, which collect() checked through the folder's name). STAGED itself is never changed (MJS F73); a complete folder
    of the new name is reused as is. STAGED when its manifest already names WON."""
    staged, won = Path(staged), Path(won)
    m = BASE.fullmatch(won.name)
    manifest = json.loads((staged / "manifest.json").read_text())
    based = manifest.get("base")
    if not m or not isinstance(based, dict) or based.get("commit") != commit or not base_meta(won, commit):
        raise ValueError(f"portable code: {won} is not a base of {commit} that {staged.name}'s manifest can name")
    if based.get("folder") == won.name:
        return staged, STAGE.fullmatch(staged.name)[1]
    manifest["base"] = {"folder": won.name, "commit": commit, "bundle_sha256": m[1]}
    mbytes = (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode()
    listed = {n: h for h, _, n in (ln.partition("  ") for ln in (staged / "SHA256SUMS").read_text().splitlines())}
    if "manifest.json" not in listed or "SHA256SUMS" in listed:
        raise ValueError(f"portable code: {staged.name}/SHA256SUMS does not list the stage's files")
    listed["manifest.json"] = sha256(mbytes)
    sums = "".join(f"{listed[n]}  {n}\n" for n in sorted(listed)).encode()
    digest = sha256(sums)
    dest = staged.parent / ("code-" + digest)
    if complete_stage(dest) and (dest / "manifest.json").read_bytes() == mbytes:
        return dest, digest
    tmp = Path(tempfile.mkdtemp(prefix=".code-", dir=staged.parent))
    try:
        for name in listed:
            if name == "manifest.json":
                continue
            try:
                os.link(staged / name, tmp / name)
            except OSError:
                shutil.copy2(staged / name, tmp / name)
        (tmp / "manifest.json").write_bytes(mbytes)
        (tmp / "SHA256SUMS").write_bytes(sums)
        if not dest.exists():  # an existing folder of that name holds these very bytes: keep it as it is
            os.chmod(tmp, 0o755)
            tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest, digest


def total_size(*folders):
    return sum(p.stat().st_size for f in folders for p in Path(f).rglob("*") if p.is_file())


def options(values):
    """The scheduler options a portable code half may carry: -d, -c, -m, -t, -n, --key and --priority, each once (exact
    spellings), and MJS F75's --rerun-failed once (m7-rerunfail1). No --portable/--input (added here), image, host, env, dir,
    post-command or schedule escape."""
    flags = {"-d", "--detach"}
    pairs = {"-c": "cpu", "--cpus": "cpu", "-m": "memory", "--mem": "memory", "-t": "time", "--timeout": "time",
             "-n": "name", "--name": "name", "--key": "key", "--priority": "priority"}
    result, seen, i = [], set(), 0
    while i < len(values):
        value = values[i]
        if value in flags:
            result.append(value)
            i += 1
            continue
        if value == "--rerun-failed":
            if "rerun" in seen:
                raise ValueError("duplicate portable code-half scheduler option: rerun-failed")
            seen.add("rerun")
            result.append(value)
            i += 1
            continue
        if value not in pairs or i + 1 == len(values):
            raise ValueError("unsupported portable code-half scheduler option: " + value)
        field, arg = pairs[value], values[i + 1]
        if field in seen:
            raise ValueError("duplicate portable code-half scheduler option: " + field)
        seen.add(field)
        if field == "cpu" and (not arg.isdigit() or not 1 <= int(arg) <= 16):
            raise ValueError("portable code-half cpus must be 1..16")
        if field == "memory":
            m = re.fullmatch(r"([1-9][0-9]*)([KMG])", arg)
            if not m or int(m[1]) * 1024 ** ("KMG".index(m[2]) + 1) > 16 * 1024 ** 3:
                raise ValueError("portable code-half memory must be at most 16G (the farm's per-job limit; K/M/G units)")
        if field == "time" and not re.fullmatch(r"[1-9][0-9]*[smh]?", arg):
            raise ValueError("invalid portable code-half timeout")
        if field in {"key", "name"} and not re.fullmatch(r"[A-Za-z0-9_.-]+", arg):
            raise ValueError("invalid portable code-half " + field)
        if field == "priority" and not re.fullmatch(r"-?[0-9]+", arg):
            raise ValueError("invalid portable code-half priority")
        result.extend([value, arg])
        i += 2
    if not {"cpu", "memory", "time", "key"} <= seen:
        raise ValueError("portable code-half submits require -c, -m, -t and --key")
    return result


def main(argv=None):
    import argparse
    ap = argparse.ArgumentParser(description="the portable code half's preparation job (run.py submits it; never run it by hand)")
    sub = ap.add_subparsers(dest="verb", required=True)
    p = sub.add_parser("prepare")
    p.add_argument("--key", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--rev", required=True)
    p.add_argument("--base")
    p.add_argument("--base-from")
    p.add_argument("--ref", action="append", default=[])
    p.add_argument("--snapshot", required=True)
    p.add_argument("--snap-digest", required=True)
    p.add_argument("--snap-kind", required=True)
    p.add_argument("command", nargs=argparse.REMAINDER)
    a = ap.parse_args(argv)
    command = a.command[1:] if a.command[:1] == ["--"] else a.command
    if not command:
        ap.error("prepare needs -- CMD...")
    prepare(a.key, a.rev, a.ref, command, a.snapshot, a.snap_digest, a.snap_kind, a.out, base=a.base, base_from=a.base_from)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"portable-code-prep: {error}", file=sys.stderr)
        sys.exit(2)
