#!/usr/bin/env python3
"""The portable code half's job entry (m7-gatefarm2), started by portable_code_entry.sh with the bundled Python.

    python3 code-DIGEST/entry.py code-DIGEST SNAPSHOT WORK CMD...

Everything it reads is in the job's own folder: the staged folder (manifest, layers.txt, repo.bundle), the tool layer folders
(m7-toollayers1: entry.sh verified each against its name and unpacked them into WORK/tools), the base folder
`code-base-<sha>/` the manifest names (m7-thinbundle1: repo.bundle is then thin over it), the submodule folder
`code-subs-<sha>/` the manifest names (the submodule tars) and the snapshot copy; WORK is $MJS_SCRATCH/code-work, outside
the job folder (m7-scratchwork1: MJS never copies it back; the checkout, build, home, tmp and cache go there too), or the job
folder's code-work on an older MJS or a local run. It refuses a manifest whose layer list differs from layers.txt.
It fetches the base bundle first (its sha256 must equal its folder name), then REV from the bundle
(git checks every object id and the thin bundle's prerequisites; a missing base is `MJS GAP:`, a wrong one an error, exit 2,
never a PASS); a manifest without a base takes the full bundle alone. It re-creates each pinned submodule
and checks its tree id, links `.venv` and `bin` to the closure, installs the verified snapshot (tools/mjs/codesnap.py install),
applies the maspsx patches, configures the code-only graph and runs CMD. Like code_entry.py it creates neither disks/ nor
extract/ and never runs extraction. Standard tools a check needs and the host lacks: `MJS GAP: ... needs standard X` (exit 2).
"""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import time


def gap(what):
    print(f"MJS GAP: portable code half needs standard {what}", file=sys.stderr, flush=True)
    return 2


def job_checkout(staged):
    """The folder run.py names a code-portable job's relative inputs against: the job folder's `code-work/repo` (STAGED's parent
    is the job folder). It stays the anchor when the checkout itself is in $MJS_SCRATCH (m7-scratchwork1): run.py cannot know
    where the job runs, and older REVs' entries always ran there (m7-scratchwork1fix1)."""
    return staged.parent / "code-work" / "repo"


def absolute_verdicts(cwd):
    """run.py names the code-portable job's `MML_VERDICTS` relative to the job folder's checkout CWD (job_checkout():
    `../../verdicts-<hash>/...`, an input MJS copied into the job folder); make it absolute against CWD before the command starts,
    so the command (its checkout possibly in $MJS_SCRATCH, m7-scratchwork1fix1) and a tool that loads lint_accepted in a
    subprocess with another cwd still find the manifest (m7-lintverdict1; tools/mjs/verdicts.py absolute_env does the same)."""
    value = os.environ.get("MML_VERDICTS")
    if value and not os.path.isabs(value):
        os.environ["MML_VERDICTS"] = os.path.normpath(os.path.join(str(cwd), value))


def run(args, cwd=None, **kw):
    subprocess.run(list(map(str, args)), cwd=cwd, check=True, **kw)


def out(args, cwd=None):
    return subprocess.check_output(list(map(str, args)), cwd=cwd, text=True).strip()


def standard_needs(command):
    """The host C compilers COMMAND needs from the job's host (`make pc-check` and host-compiling tests run gcc/cc; the
    functest build (tools/pc/functest_mjs.py --build-portable) links pc_functest with gcc/g++ and checks it with ldd)."""
    text = " ".join(command)
    if re.search(r"functest_mjs\.py --build", text):
        return ("gcc", "cc", "g++", "ldd")
    return ("gcc", "cc") if re.search(r"pc-check|pytest|mergetests", text) else ()


def base_bundle(staged, manifest):
    """(base.bundle path, commit) of the base folder the manifest names, beside STAGED in the job's folder, or None (a full
    bundle). A base folder that is missing raises Gap (MJS did not copy the input); one whose bundle does not hash to its
    name, or a malformed manifest entry, raises ValueError."""
    base = manifest.get("base")
    if base is None:
        return None
    m = re.fullmatch(r"code-base-([0-9a-f]{64})", str(base.get("folder", ""))) if isinstance(base, dict) else None
    if not m or base.get("bundle_sha256") != m[1] or not re.fullmatch(r"[0-9a-f]{40}", str(base.get("commit", ""))):
        raise ValueError("portable-code: the manifest names no valid base folder")
    folder = staged.parent / m[0]
    bundle = folder / "base.bundle"
    if folder.is_symlink() or not bundle.is_file():
        raise Gap(f"MJS GAP: portable code half: thin bundle base {m[0]} missing (not copied into the job folder)")
    if sha256_file(bundle) != m[1]:
        raise ValueError(f"portable-code: base bundle {m[0]}/base.bundle does not hash to its folder name (corrupt)")
    return bundle, base["commit"]


class Gap(Exception):
    """An input MJS should have copied is missing: the message is the `MJS GAP:` line (exit 2)."""


def extract(tar_path, dest):
    with tarfile.open(tar_path) as archive:
        archive.extractall(dest, filter="data")


def subs_dir(staged, manifest):
    """The folder holding the submodule tars: the content-named `code-subs-<sha>/` beside STAGED the manifest names
    (m7-thinbundle1; its SHA256SUMS must hash to its name and list the right files: missing is Gap, corrupt ValueError), or
    STAGED itself (older manifests: the tars were in it, checked by entry.sh)."""
    subs = manifest.get("subs")
    if subs is None:
        return staged
    m = re.fullmatch(r"code-subs-([0-9a-f]{64})", str(subs.get("folder", ""))) if isinstance(subs, dict) else None
    if not m:
        raise ValueError("portable-code: the manifest names no valid submodule folder")
    folder = staged.parent / m[0]
    if folder.is_symlink() or not (folder / "SHA256SUMS").is_file():
        raise Gap(f"MJS GAP: portable code half: submodule archives {m[0]} missing (not copied into the job folder)")
    sums = (folder / "SHA256SUMS").read_bytes()
    if sha256_file_bytes(sums) != m[1]:
        raise ValueError(f"portable-code: {m[0]}/SHA256SUMS does not hash to its folder name (corrupt)")
    for line in sums.decode().splitlines():
        want, _, name = line.partition("  ")
        if "/" in name or not (folder / name).is_file() or sha256_file(folder / name) != want:
            raise ValueError(f"portable-code: {m[0]}/{name} is missing or corrupt")
    return folder


def sha256_file_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def submodules(root, staged, subs):
    """Re-create each pinned submodule from its archive in STAGED (subs_dir()) (parents first) and check its tree id against
    the manifest."""
    for sub in subs:
        path = root / sub["path"]
        path.mkdir(parents=True, exist_ok=True)
        extract(staged / ("sub-" + sub["path"].replace("/", "--") + ".tar"), path)
        run(["git", "init", "-q", path])
        run(["git", "add", "-A", "-f"], path)
        for nested in subs:
            if nested["path"].startswith(sub["path"] + "/"):
                rel = nested["path"][len(sub["path"]) + 1:]
                run(["git", "update-index", "--add", "--cacheinfo", f"160000,{nested['commit']},{rel}"], path)
        tree = out(["git", "write-tree"], path)
        if tree != sub["tree"]:
            raise ValueError(f"portable-code: submodule {sub['path']} tree {tree} differs from the pinned {sub['tree']}")
        env = dict(os.environ, GIT_AUTHOR_DATE="@0 +0000", GIT_COMMITTER_DATE="@0 +0000")
        run(["git", "commit", "-q", "--no-verify", "-m", "pinned " + sub["commit"]], path, env=env)


LAYER = re.compile(r"tools-[a-z]+-[0-9a-f]{64}")


def check_layers(staged, manifest):
    """The manifest's layer list is layers.txt's (the list entry.sh verified), every listed layer folder is beside STAGED, and
    they are the four tool layers (the submodules come in the manifest's `code-subs-<sha>` folder, subs_dir()): else
    ValueError (a mismatch is refused)."""
    listed = (staged / "layers.txt").read_text().split()
    names = manifest.get("layers")
    if names != listed or len(set(listed)) != len(listed) or not all(LAYER.fullmatch(n) for n in listed):
        raise ValueError("portable-code: the manifest's layers differ from layers.txt")
    tools = sorted(n.split("-")[1] for n in listed)
    if tools != sorted(["python", "venv", "binutils", "psxcc"]):
        raise ValueError(f"portable-code: the manifest names tool layers {tools}, not python, venv, binutils and psxcc")
    for name in listed:
        folder = staged.parent / name
        if folder.is_symlink() or not (folder / "layer.tar").is_file():
            raise ValueError(f"portable-code: layer {name} missing in the job folder")


def clone(root, staged, manifest, based):
    """ROOT: a new repository with REV checked out from the staged bundle and every tip present. BASED (base_bundle()): the
    base bundle is fetched first and the thin bundle must apply over it (git checks its prerequisites and every object id)."""
    rev = manifest["rev"]
    run(["git", "init", "-q", root])
    bundle = staged / "repo.bundle"
    if based is not None:
        # the base first, then the thin bundle over it: git refuses the thin bundle if the base lacks its prerequisites
        run(["git", "fetch", "-q", "--no-tags", based[0], "+refs/mjs-base/*:refs/mjs-base/*"], root)
        if out(["git", "rev-parse", "refs/mjs-base/base^{commit}"], root) != based[1]:
            raise ValueError(f"portable-code: base bundle holds no commit {based[1]}")
        if subprocess.run(["git", "bundle", "verify", "-q", str(bundle)], cwd=root, stdout=subprocess.DEVNULL,
                          stderr=subprocess.DEVNULL).returncode:
            raise ValueError(f"portable-code: thin bundle does not apply over base {based[1]} (wrong base)")
    run(["git", "fetch", "-q", "--no-tags", bundle, "+refs/mjs-portable/*:refs/mjs-portable/*"], root)
    run(["git", "remote", "add", "origin", bundle], root)
    run(["git", "checkout", "-q", "--detach", rev], root)
    if out(["git", "rev-parse", "HEAD"], root) != rev:
        raise ValueError("portable-code: checkout is not REV")
    for ref in manifest["refs"]:
        run(["git", "cat-file", "-e", ref + "^{commit}"], root)


def main(argv):
    if len(argv) < 4:
        raise ValueError("portable-code: STAGED SNAPSHOT WORK CMD... required")
    staged, snap, work = Path(argv[0]).absolute(), Path(argv[1]).absolute(), Path(argv[2])
    command = argv[3:]
    manifest = json.loads((staged / "manifest.json").read_text())
    rev = manifest["rev"]
    try:
        based = base_bundle(staged, manifest)
        subs_from = subs_dir(staged, manifest)
    except Gap as missing:
        print(missing, file=sys.stderr, flush=True)
        return 2
    if (not re.fullmatch(r"[0-9a-f]{40}", rev) or manifest.get("command") != command
            or manifest["snapshot"]["folder"] != snap.name):
        raise ValueError("portable-code: the job's command or snapshot differs from the staged manifest")
    check_layers(staged, manifest)
    have = tuple(int(v) for v in os.confstr("CS_GNU_LIBC_VERSION").split()[-1].split(".")[:2])
    need = tuple(manifest["glibc"])
    if have < need:
        return gap(f"glibc >= {need[0]}.{need[1]} (has {have[0]}.{have[1]})")
    tools = work / "tools"
    # m7-gittmpl1: git's template folder is its own empty folder, never TMPDIR: `git init` copies the whole template, and under
    # TMPDIR the other pytest workers (and multiprocessing's pymp-*) remove folders mid-copy: "fatal: cannot stat template" (128)
    for name in ("home", "tmp", "cache", "gittemplate"):
        (work / name).mkdir(parents=True, exist_ok=True)
    cpus = max(1, min(16, int(os.environ.get("MJS_CPUS", "4"))))
    os.environ.update(PATH=f"{tools / 'bin'}:{tools / 'sys/usr/bin'}:/usr/bin:/bin", HOME=str(work / "home"),
                      TMPDIR=str(work / "tmp"), MML_TMPDIR=str(work / "tmp"), XDG_CACHE_HOME=str(work / "cache"),
                      GIT_EXEC_PATH=str(tools / "bin"), GIT_CONFIG_NOSYSTEM="1", GIT_TEMPLATE_DIR=str(work / "gittemplate"),
                      MAKEFLAGS=f"JOBS={cpus} PC_JOBS={cpus}", OMP_NUM_THREADS=str(cpus), PYTHON_CPU_COUNT=str(cpus),
                      MML_SPLAT_JOBS=str(cpus), MML_ARC_JOBS=str(cpus), MML_CODE_ONLY=rev, MML_PORTABLE_CODE="1",
                      MML_PORTABLE_JOB=str(staged.parent))
    # MML_PORTABLE_JOB: the job's own folder (STAGED's parent), which MJS copies back; the checkout may be in $MJS_SCRATCH
    # (m7-scratchwork1), so a command that returns files (functest_mjs.py --build-portable) writes them here (m7-lane6land1)
    for tool in standard_needs(command):
        if not shutil.which(tool):
            return gap(tool)
    start = time.monotonic()
    root = work / "repo"
    run(["git", "config", "--global", "user.name", "MML MJS job"])
    run(["git", "config", "--global", "user.email", "mjs@localhost"])
    clone(root, staged, manifest, based)
    submodules(root, subs_from, manifest["submodules"])
    (root / ".venv" / "bin").mkdir(parents=True)
    for name in ("python", "python3"):
        (root / ".venv" / "bin" / name).symlink_to(tools / "py" / "bin" / "python3")
    (root / "bin").symlink_to(tools / "psx")
    # these two tool links are not source changes; there is no disks link
    # GIT_TEMPLATE_DIR is an empty folder (no host templates), so git init made no .git/info
    (root / ".git" / "info").mkdir(parents=True, exist_ok=True)
    with (root / ".git" / "info" / "exclude").open("a") as exclude:
        exclude.write("\n/.venv\n/bin\n")
    sys.path.insert(0, str(root / "tools" / "mjs"))
    import codesnap
    split = manifest["snapshot"]["kind"] == "split"
    codesnap.install(snap, root, rev, manifest["snapshot"]["digest"], split=split)
    run(["bash", "tools/maspsx-patch.sh", "apply"], root)
    run([".venv/bin/python", "configure.py", "--code-only"], root)
    print(f"code-entry: rev={rev} snapshot={'split' if split else 'revision'} route=portable cpus={cpus} "
          f"node={os.environ.get('MJS_NODE')} glibc={have[0]}.{have[1]} disks={(root / 'disks').exists()} "
          f"extract={(root / 'extract').exists()} bootstrap={time.monotonic() - start:.1f}s", flush=True)
    # against the job folder's checkout, never ROOT: ROOT is in $MJS_SCRATCH when MJS gives one (m7-scratchwork1fix1)
    absolute_verdicts(job_checkout(staged))
    start = time.monotonic()
    result = subprocess.run(["nice", "-n", "19", *command], cwd=root)
    print(f"code-entry: exit={result.returncode} wall={time.monotonic() - start:.1f}s rev={rev}", flush=True)
    return result.returncode


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError, tarfile.TarError) as error:  # never a PASS
        print(f"portable-code: {error}", file=sys.stderr, flush=True)
        sys.exit(2)
