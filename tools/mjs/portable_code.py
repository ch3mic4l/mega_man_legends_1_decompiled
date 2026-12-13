#!/usr/bin/env python3
"""Stage a gate's code half as a real `--portable` MJS job (m7-gatefarm2): only its own folder, no /mjs path, no image.

A code half (tools/mjs/gate.py: a tip/final gate's code checks, or a commit gate's code-only `make check` parts) used to run in
the MML image through tools/mjs/code_entry.py, which `git show`s itself from /mjs/repos/mml.git and reads the snapshot from
/mjs/runs/mml-codesnap: house-only in practice (0 of 31 code halves on the farm on 2026-12-09). This module's preparation
MJS job (`prepare`, m7-gatefarm2fix1: never on the submitting host) stages its `--input`s instead (the staged folder, one per layer, the snapshot), and the job (tools/mjs/portable_code_entry.sh, then portable_code_entry.py) uses nothing else:

* `code-<DIGEST>/` (per submission, named by DIGEST = sha256 of its SHA256SUMS): `entry.sh` and `entry.py` (REV's
  committed tools/mjs/portable_code_entry.{sh,py}), `manifest.json` (REV, the command, the extra tip refs, each submodule's
  pinned commit, tree id and layer, every layer it needs, the snapshot's folder name and SHA256SUMS digest), `layers.txt`
  (the layer names, one per line; the job argv names it as `layers-<sha256 of layers.txt>`) and `repo.bundle` (`git bundle`
  of REV and the tips branchclash compares; git checks every object id when the job clones it). No tools, no submodules.
* one `--input` per stable content-addressed layer (m7-toollayers1; tools/mjs/layers.py, docs/mjs.md "Tool layers"):
  `tools-python-<sha>`, `tools-venv-<sha>`, `tools-binutils-<sha>`, `tools-psxcc-<sha>` (Python 3.14 and its standard
  library; the venv's site-packages; ninja, make, git, configure.CPP's cpp, the mipsel binutils and the gcc sanitizer
  runtimes; the PS1 compilers `bin/gcc-*/`, never `bin/pcsx-redux`), each with the non-glibc libraries its programs load, every ELF at most GLIBC_MAX
  (the farm's 2.39; checked here and again in the job), and one `sub-<path>-<sha>` per pinned submodule (`git archive` of
  its pinned commit; the job re-creates its tree and checks the tree id). MJS keeps one copy of each name on the farm and
  per home host (F78; F79 pins `tools-*` and `sub-*`), so a revision or a venv bump re-sends only what changed.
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

sys.path.insert(0, str(Path(__file__).resolve().parent))
import layers  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
GLIBC_MAX = layers.GLIBC_MAX
sanitizer_runtimes = layers.sanitizer_runtimes  # in the binutils layer (m7-sanbuildfarm1fix1; tools/mjs/layers.py)
STAGE = re.compile(r"code-([0-9a-f]{64})")
TOOLS = re.compile(r"code-tools-([0-9a-f]{64})")      # format 2 jobs (before m7-toollayers1): parse_argv still reads them
LAYERSET = re.compile(r"layers-([0-9a-f]{64})")
SNAP = re.compile(r"[0-9a-f]{40}|split-[0-9a-f]{64}")
ENTRY_FILES = ("tools/mjs/portable_code_entry.sh", "tools/mjs/portable_code_entry.py")
LIMIT = 2 * 1024 ** 3  # the staged per-submission folder plus every layer (MJS refuses an input folder over 4 GiB)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def cache_dir():
    return Path(os.environ.get("MML_TMPDIR", Path.home() / ".cache/mml-tmp")) / "mjs-portable"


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


def stage(sha, command, snapshot, snap_digest, snap_kind, refs=(), root=ROOT, cache=None, search=()):
    """(staged folder, DIGEST, [layer folders]): the per-submission folder for a code half of COMMAND at SHA and the layers it
    names (tools first, in layers.CODE_LAYERS order, then one per pinned submodule). Layers land in CACHE (reused by name and
    fingerprint; SEARCH: sibling caches to link a built layer from, layers.cached)."""
    if not re.fullmatch(r"[0-9a-f]{40}", sha) or not SNAP.fullmatch(Path(snapshot).name):
        raise ValueError("portable code: expected a full revision and a snapshot folder")
    refs = sorted(dict.fromkeys(r for r in refs if r != sha))
    if any(not re.fullmatch(r"[0-9a-f]{40}", r) for r in refs):
        raise ValueError("portable code: --code-ref takes full SHAs")
    cache = cache_dir() if cache is None else Path(cache)
    cache.mkdir(parents=True, exist_ok=True)
    tool_layers = layers.code_layers(root, cache, search)
    need = max((tuple(rec["glibc"]) for _f, rec in tool_layers), default=(0, 0))
    subs = pinned_submodules(root, sha)
    check_layout([sha, *refs], root)
    sub_layers = [layers.sub_layer(p, c, checkout, cache) for p, c, _t, checkout in subs]
    folders = [f for f, _rec in tool_layers] + sub_layers
    for folder in folders:
        layers.check_plain(folder)      # no link or special file in any layer (MJS caches only plain folders)
    names = [f.name for f in folders]
    listing, set_id = layers.layer_set(names)
    entry = {name: git("show", f"{sha}:{name}", cwd=root) for name in ENTRY_FILES}
    manifest = {"format": 2, "rev": sha, "refs": refs, "command": list(command),
                "submodules": [{"path": p, "commit": c, "tree": t, "layer": f.name}
                               for (p, c, t, _), f in zip(subs, sub_layers)],
                "layers": names, "layerset": set_id, "glibc": list(need),
                "tools": [{"name": f.name, "layer": rec["layer"], "glibc": rec["glibc"]} for f, rec in tool_layers],
                "snapshot": {"folder": Path(snapshot).name, "digest": snap_digest, "kind": snap_kind},
                "entry": {name: sha256(body) for name, body in entry.items()}}
    mbytes = (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode()
    small = {"manifest.json": mbytes, "layers.txt": listing, "entry.sh": entry[ENTRY_FILES[0]],
             "entry.py": entry[ENTRY_FILES[1]]}
    sums = "".join(f"{sha256(body)}  {name}\n" for name, body in sorted(small.items())).encode()
    digest = sha256(sums)
    dest = cache / ("code-" + digest)
    if dest.is_dir() and (dest / "SHA256SUMS").is_file() and (dest / "SHA256SUMS").read_bytes() == sums \
            and (dest / "repo.bundle").is_file():
        return dest, digest, folders  # the same submission again (same key, same job)
    tmp = Path(tempfile.mkdtemp(prefix=".code-", dir=cache))
    try:
        for name, body in small.items():
            (tmp / name).write_bytes(body)
        (tmp / "SHA256SUMS").write_bytes(sums)
        heads = [f"{sha}:refs/heads/mjs-rev"] + [f"{r}:refs/heads/mjs-tip-{i}" for i, r in enumerate(refs)]
        # `git bundle create` takes rev-list arguments; temporary refs name the tips (a bare SHA gives no ref in the bundle)
        tag = "refs/mjs-portable/" + digest[:16]
        try:
            for i, h in enumerate(heads):
                git("update-ref", f"{tag}/{i}", h.split(":", 1)[0], cwd=root)
            subprocess.run(["git", "bundle", "create", "-q", str(tmp / "repo.bundle"),
                            *[f"{tag}/{i}" for i in range(len(heads))]], cwd=root, check=True)
        finally:
            for i in range(len(heads)):
                subprocess.run(["git", "update-ref", "-d", f"{tag}/{i}"], cwd=root, stderr=subprocess.DEVNULL)
        total = total_size(tmp, *folders)
        if total > LIMIT:
            raise ValueError(f"portable code: staged inputs of {total} bytes exceed {LIMIT}")
        os.chmod(tmp, 0o755)
        if dest.exists():
            shutil.rmtree(dest)
        tmp.rename(dest)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return dest, digest, folders


def job_argv(staged, digest, set_id, snapshot, command):
    """The job's command: names only its own inputs (by base name; MJS copies each into the job's folder). SET_ID is
    `layers-<sha256 of layers.txt>`: the layer folders themselves are inputs the staged layers.txt lists."""
    return ["sh", f"{Path(staged).name}/entry.sh", Path(staged).name, digest, Path(set_id).name, Path(snapshot).name,
            *command]


def parse_argv(argv):
    """(staged name, DIGEST, layer-set id or (format 2) tools name, snapshot name, command) when ARGV has job_argv's shape,
    else None."""
    if (not isinstance(argv, list) or len(argv) < 7 or not all(isinstance(a, str) for a in argv) or argv[0] != "sh"):
        return None
    m = STAGE.fullmatch(argv[2])
    if not m or m[1] != argv[3] or argv[1] != argv[2] + "/entry.sh" \
            or not (LAYERSET.fullmatch(argv[4]) or TOOLS.fullmatch(argv[4])) or not SNAP.fullmatch(argv[5]):
        return None
    return argv[2], argv[3], argv[4], argv[5], argv[6:]


# --- the preparation job (m7-gatefarm2fix1, review finding 1: no staging, closure scan or hygiene check on the submitting host) ---
# run.py submits `portable_code.py prepare` as ONE code-only MJS job at the committed revision (tools/mjs/code_entry.py: REV's
# checkout with its pinned submodules, the image's tools, the PS1 compilers, no disc), keyed by prep_key: the same revision, tips,
# command, snapshot and image are a key hit (MJS returns the finished job), never a second run. The job runs the publication
# guard's tip layout rule (check_layout), builds (or reuses) the layers and writes the per-submission folder and its record, all
# in its own per-key folder PREP_BASE/<key>/ (m7-prepfarm1): record.json, code-<DIGEST>/, one folder per layer (m7-toollayers1:
# tools-<layer>-<sha>/, sub-<path>-<sha>/) and index/ (the layer fingerprints). A layer an earlier preparation built at home is
# hard-linked from its key folder (layers.cached), not rebuilt or re-hashed. It never submits a job.
# The host creates that folder empty before it submits (MJS mirrors the nearest EXISTING folder of a path a command names: a missing
# one would fall back to the whole PREP_BASE, over the farm's 4 GB per-job limit, and keep the job home) and names it on the
# command line (--out): on the farm a job may write only the /mjs/runs/<folder>/<subfolder> paths its command names. The host
# waits on it, then collect() reads only that record and the names and sizes of what it lists (a missing or mismatched artifact is
# an `MJS GAP:` failure, nothing submitted). Format 1's shared layout (PREP_BASE/prep/<key>.json and shared code-* folders) is
# never read: PREP_FORMAT is part of the key, so every submission of a new format is a new key (format 3: layers).
PREP_BASE = Path("/mjs/runs/mml-codeprep")
PREP_FORMAT = 3
RECORD = "record.json"
KEY = re.compile(r"mml-codeprep-[0-9a-f]{12}-[0-9a-f]{20}")


class PrepGap(Exception):
    """The preparation job's result is missing or does not match the submission (the message is the `MJS GAP:` line)."""


def prep_base():
    return Path(os.environ.get("MML_CODEPREP_DIR") or PREP_BASE)


def norm_refs(sha, refs):
    return sorted(dict.fromkeys(r for r in refs if r != sha))


def prep_key(sha, refs, command, snapshot, snap_digest, image):
    """The preparation job's MJS --key: REV, the tips, the command, the snapshot and the image (whose tools form the closure)."""
    body = json.dumps([PREP_FORMAT, sha, norm_refs(sha, refs), list(command), Path(snapshot).name, snap_digest, image])
    return f"mml-codeprep-{sha[:12]}-{sha256(body.encode())[:20]}"


def out_dir(key, base=None):
    """The preparation job's own output folder: BASE/<key> (the only place under /mjs/runs it writes)."""
    if not KEY.fullmatch(key):
        raise ValueError("portable code: invalid preparation key " + key)
    return (prep_base() if base is None else Path(base)) / key


def prep_command(key, sha, refs, snapshot, snap_digest, snap_kind, command, base=None):
    """The command the preparation job runs in REV's checkout (code_entry.py's cwd); it names its output folder (--out)."""
    return [".venv/bin/python", "tools/mjs/portable_code.py", "prepare", "--key", key, "--out", str(out_dir(key, base)),
            "--rev", sha,
            *(a for r in norm_refs(sha, refs) for a in ("--ref", r)), "--snapshot", str(snapshot),
            "--snap-digest", snap_digest, "--snap-kind", snap_kind, "--", *command]


def record_path(key, base=None):
    return out_dir(key, base) / RECORD


def prepare(key, sha, refs, command, snapshot, snap_digest, snap_kind, out, root=ROOT):
    """In the preparation job: fetch the tips, stage (layout rule, layers, bundle) inside OUT (the folder the host created and
    named on the command line) and write the record there; nothing is written anywhere else (a layer found in a sibling key
    folder is hard-linked INTO OUT). Safe to rerun: every output is content-named and written by rename."""
    out = Path(out)
    if not KEY.fullmatch(key) or out.name != key:
        raise ValueError("portable code: invalid preparation key or output folder " + f"{key} {out}")
    if out.is_symlink() or not out.is_dir():
        raise ValueError(f"portable code: output folder {out} missing (the submitting host creates it before the job)")
    refs = norm_refs(sha, refs)
    for r in refs:
        if subprocess.run(["git", "cat-file", "-e", r + "^{commit}"], cwd=root, stderr=subprocess.DEVNULL).returncode:
            git("fetch", "-q", "origin", r, cwd=root)
    staged, digest, folders = stage(sha, command, snapshot, snap_digest, snap_kind, refs, root, out, search=[out.parent])
    sizes = [{"name": f.name, "size": (f / layers.TAR).stat().st_size} for f in folders]
    record = {"format": PREP_FORMAT, "key": key, "rev": sha, "refs": refs, "command": list(command),
              "snapshot": Path(snapshot).name, "staged": staged.name, "digest": digest, "layers": sizes,
              "layers_size": sum(x["size"] for x in sizes), "staged_size": total_size(staged)}
    atomic_write(out / RECORD, (json.dumps(record, sort_keys=True, indent=1) + "\n").encode())
    print(f"portable-code-prep: key={key} staged={staged.name} layers={' '.join(f.name for f in folders)} "
          f"bytes={record['staged_size'] + record['layers_size']}", flush=True)
    return record


def collect(key, sha, refs, command, snapshot, base=None):
    """On the host, after the preparation job ended: (staged folder, DIGEST, [layer folders], record), or PrepGap. Reads the
    record, the per-submission SHA256SUMS and layers.txt (a few hundred bytes) and file names and sizes; nothing is built,
    hashed in bulk or checked."""
    gap = f"MJS GAP: portable code preparation {key}: "
    out = out_dir(key, base)
    path = out / RECORD
    if out.is_symlink() or not path.is_file() or path.is_symlink():
        raise PrepGap(gap + f"its record {path} is missing (the preparation job wrote none); nothing submitted")
    try:
        rec = json.loads(path.read_text())
    except ValueError:
        raise PrepGap(gap + f"its record {path} is not JSON; nothing submitted") from None
    want = {"key": key, "rev": sha, "refs": norm_refs(sha, refs), "command": list(command), "snapshot": Path(snapshot).name}
    if not isinstance(rec, dict) or rec.get("format") not in (2, PREP_FORMAT) or any(rec.get(k) != v for k, v in want.items()):
        raise PrepGap(gap + "its record is for another submission (revision, tips, command or snapshot); nothing submitted")
    if rec["format"] == 2:
        return collect_format2(gap, out, rec)
    digest, listed = rec.get("digest"), rec.get("layers")
    if not (isinstance(digest, str) and rec.get("staged") == "code-" + digest and STAGE.fullmatch(rec["staged"])
            and isinstance(listed, list) and listed
            and all(isinstance(x, dict) and isinstance(x.get("name"), str) and layers.NAME.fullmatch(x["name"])
                    and isinstance(x.get("size"), int) for x in listed)):
        raise PrepGap(gap + "its record names no valid staged folder or layer list; nothing submitted")
    staged = out / rec["staged"]
    sums = staged / "SHA256SUMS"
    if staged.is_symlink() or not sums.is_file() or sha256(sums.read_bytes()) != digest:
        raise PrepGap(gap + f"staged folder {staged} is missing or does not match its DIGEST; nothing submitted")
    if not all((staged / n).is_file() for n in ("repo.bundle", "manifest.json", "layers.txt")):
        raise PrepGap(gap + f"staged folder {staged} lacks repo.bundle, manifest.json or layers.txt; nothing submitted")
    if (staged / "layers.txt").read_text().split() != [x["name"] for x in listed]:
        raise PrepGap(gap + f"staged folder {staged}: layers.txt differs from the record's layer list; nothing submitted")
    folders = []
    for x in listed:
        folder = out / x["name"]
        tar = folder / layers.TAR
        if folder.is_symlink() or tar.is_symlink() or not tar.is_file() or tar.stat().st_size != x["size"] \
                or sorted(p.name for p in folder.iterdir()) != [layers.TAR]:
            raise PrepGap(gap + f"layer {folder} is missing, not plain or not the size the job recorded; nothing submitted")
        folders.append(folder)
    return staged, digest, folders, rec


def collect_format2(gap, out, rec):
    """A record a revision before m7-toollayers1 wrote (its committed `prepare` runs in the job: format 2, one
    `code-tools-<SHA>/tools.tar`): (staged folder, DIGEST, [tools folder], record), submitted in that revision's own form
    (its entry takes the tools folder's name in the argv slot; argv_slot)."""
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
    return staged, digest, [tools], dict(rec, layers_size=rec["tools_size"])


def argv_slot(folders, rec):
    """The job argv's fifth word: `layers-<sha>` of the layer list (format 3), or the one tools folder's name (format 2)."""
    return folders[0].name if rec.get("format") == 2 else layers.layer_set([f.name for f in folders])[1]


def total_size(*folders):
    return sum(p.stat().st_size for f in folders for p in Path(f).rglob("*") if p.is_file() and not p.is_symlink())


def options(values):
    """The scheduler options a portable code half may carry: -d, -c, -m, -t, -n, --key and --priority, each once (exact
    spellings). No --portable/--input (added here), image, host, env, dir, post-command or schedule escape."""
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
    p.add_argument("--ref", action="append", default=[])
    p.add_argument("--snapshot", required=True)
    p.add_argument("--snap-digest", required=True)
    p.add_argument("--snap-kind", required=True)
    p.add_argument("command", nargs=argparse.REMAINDER)
    a = ap.parse_args(argv)
    command = a.command[1:] if a.command[:1] == ["--"] else a.command
    if not command:
        ap.error("prepare needs -- CMD...")
    prepare(a.key, a.rev, a.ref, command, a.snapshot, a.snap_digest, a.snap_kind, a.out)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"portable-code-prep: {error}", file=sys.stderr)
        sys.exit(2)
