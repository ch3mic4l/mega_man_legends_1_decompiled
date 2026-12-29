#!/usr/bin/env python3
"""Synthetic MJS transport for the shell entry points. Only the worker sees the submitted commit."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
NO_HOST = "mjs: no enabled host can ever run this job (check cpus, memory, image, --os)"


# mergetip.log 12-28 17:08, 17:13 and 17:17, run.py exit 2.
OUTAGE = "mjs-submit: [Errno 19] No such device: '/mjs/data/mml/disks/us/MEGAMAN_LEGENDS.chd'"


def install(repo):
    for name in ("mjs_job.py", "mjs_checks.sh", "merge_build.sh", "merge_candidate.sh", "merge_parts.py", "merge_dispatch.py"):
        shutil.copyfile(ROOT / "tools/orch" / name, repo / "tools/orch" / name)
    (repo / "tools/mjs").mkdir(exist_ok=True)
    (repo / "tools/pc/win").mkdir(parents=True, exist_ok=True)
    for name in ("vk_compile.py", "vk_sdk.py", "vk_inputs.py", "fsr_kept.py", "fsr_sdk.py", "jobs.py"):
        shutil.copyfile(ROOT / "tools/pc" / name, repo / "tools/pc" / name)
    shutil.copyfile(ROOT / "tools/pc/win/win_compile.py", repo / "tools/pc/win/win_compile.py")
    if not (repo / "Makefile").exists():           # --needed reads the census of a revision from tests/, tools/pc and the Makefile
        (repo / "Makefile").write_text("# a fixture's Makefile: no program of a Vulkan test is named here\n")
    if not (repo / "tests").exists():              # it refuses a revision without tests/; a changed config/symbols.* makes it read one
        (repo / "tests").mkdir()
        (repo / "tests/README.md").write_text("a fixture's tests/: no Vulkan test\n")
    shutil.copyfile(ROOT / "tools/mjs/submit.py", repo / "tools/mjs/submit.py")


def install_value_build_tools(fake):
    """The candidate has build/us, so a failing value test needs a private BASE make all."""
    fake.mkdir()
    (fake / "ninja").write_text("#!/bin/sh\nexit 0\n")
    (fake / "make").write_text(
        '#!/bin/sh -e\nif [ "$1" = all ]; then\n    mkdir -p build/us\n    touch build/us/MML.cue\nfi\n')
    for tool in ("ninja", "make"):
        (fake / tool).chmod(0o755)


def conflict(repo):
    assert not (repo / ".git/MERGE_HEAD").exists()
    tree = (repo / ".team/orch/merge-conflict").resolve(strict=True)
    assert subprocess.run(["git", "rev-parse", "--verify", "MERGE_HEAD"], cwd=tree, capture_output=True).returncode == 0
    return tree


def setup(directory, monkeypatch):
    directory.mkdir()
    (directory / "disc").write_bytes(b"x")
    for cmd in ("run.py", "mjswake.py", "mjs"):
        shim = directory / cmd
        shim.write_text(f"#!{sys.executable}\nimport runpy\nrunpy.run_path({str(Path(__file__).resolve())!r}, run_name='__main__')\n")
        shim.chmod(0o755)
    monkeypatch.setenv("FAKE_ORCH_MJS", str(directory))
    monkeypatch.setenv("MML_TMPDIR", str(directory.parent / "merge-scratch"))
    monkeypatch.setenv("MML_ORCH_MJS_RUN", str(directory / "run.py"))
    monkeypatch.setenv("MML_ORCH_MJS_WAKE", str(directory / "mjswake.py"))
    monkeypatch.setenv("PATH", str(directory) + os.pathsep + os.environ["PATH"])


def records():
    return [json.loads(p.read_text()) for p in sorted(Path(os.environ["FAKE_ORCH_MJS"]).glob("*.json"))]


def worker(job, directory):
    repo = Path(job["repo"])
    dest = directory / job["id"]
    dest.mkdir()
    env = {**os.environ, "GAME_WORK": str(dest), "MJS_JOB_ID": job["id"], "MJS_CPUS": job["cpus"], "FAKE_LIVE_REPO": str(repo), **job["env"]}
    with (dest / "log").open("w") as log:
        def run(args, cwd=dest, **kw):
            return subprocess.run(args, cwd=cwd, env=env, stdout=log, stderr=subprocess.STDOUT, **kw).returncode

        run(["git", "init", "-q"], check=True)
        run(["git", "fetch", "-q", str(repo), job["rev"]], check=True)
        run(["git", "checkout", "-q", "--detach", "FETCH_HEAD"], check=True)
        (dest / ".team/orch").mkdir(parents=True)
        if not (dest / ".venv").exists():
            (dest / ".venv").symlink_to(repo / ".venv", target_is_directory=True)
        if (dest / ".gitmodules").exists():
            run(["git", "-c", "protocol.file.allow=always", "submodule", "update", "--init", "--recursive", "--checkout"], check=True)
        if (dest / "tools/maspsx/.git").exists():
            rc = run(["bash", "tools/maspsx-patch.sh", "apply"])
            if rc:
                return rc
        # A fixture must stub both build tools before it can execute the worker.
        for name in ("make", "ninja"):
            tool = Path(shutil.which(name) or "/")
            assert directory.parent in tool.parents, f"{name} is not a fixture stub: {tool}"
        # Stand in for the outputs of the fixture make and ninja stubs.
        for root in ("asm", "expected", "build/us"):
            (dest / root).mkdir(parents=True, exist_ok=True)
        (dest / "build/us/MML.cue").touch()
        if "--merge-checkpoint" in job["options"]:
            shutil.copy(job["options"][job["options"].index("--merge-checkpoint") + 1], dest)
        return run(job["command"])


def main(argv):
    directory = Path(os.environ["FAKE_ORCH_MJS"])
    if argv == ["hosts"]:
        import time
        if os.getenv("FAKE_HOSTS") == "hang":
            time.sleep(60)
        if not os.getenv("FAKE_NO_HEADER"):
            print("HOST             STATE    RUNTIME                    SLOTS           MEM        LOAD  NOTE")
        print(os.getenv("FAKE_HOSTS", "chris-ubuntu     online   docker                     12/16       16G/48G     12.9/32  gpu on; wired"))
        return int(os.getenv("FAKE_HOST_RC", "0"))
    if argv[0] in ("logs", "status"):
        cmd, job_id = argv[:2]
        path = directory / (job_id + ".json")
        job = json.loads(path.read_text())
        stage = "part" if job["key"].startswith("mml-mergetests-") else "build"
        if os.getenv("FLAKY_READ") == stage + "-" + cmd:
            counter = directory / "reads"
            n = int(counter.read_text()) + 1 if counter.exists() else 1
            counter.write_text(str(n))
            if n <= int(os.environ["FAIL_READS"]):
                print(f"collection error number {n}", file=sys.stderr)
                return 2
        if os.getenv("FAKE_COLLECT") == stage + "-" + cmd:
            (directory / "disc").unlink(missing_ok=True)
            return 2
        if cmd == "logs":
            log = directory / job_id / "log"
            print(log.read_text() if log.exists() else "")
        else:
            print(path.read_text())
        return 0
    if len(argv) == 1:
        path = directory / (argv[0] + ".json")
        job = json.loads(path.read_text())
        part = job["key"].startswith("mml-mergetests-")
        retry = job["key"].endswith("-1" if part else "-retry1")
        cancel = os.getenv("FAKE_CANCEL") == ("part" if part else "build")
        if job["state"] == "queued" and cancel and (not retry or os.getenv("FAKE_TWICE")):
            if os.getenv("FAKE_RED"):
                assert worker(job, directory) != 0
            path.write_text(json.dumps(dict(job, active=False, state="cancelled", exit=None, reason="cancelled")))
            return 1
        if job["state"] == "queued" and (part and os.getenv("FAKE_ACTIVE_PART") or
                                         retry and os.getenv("FAKE_ACTIVE_RETRY")):
            path.write_text(json.dumps(dict(job, active=True)))
            return 1
        if job["state"] == "queued" and not os.environ.get("FAKE_WAIT_TIMEOUT"):
            if os.environ.get("FAKE_LOST") and not (job["key"].endswith("-retry1") and os.environ["FAKE_LOST"] == "once"):
                job.update(state="lost", active=False, reason="synthetic host loss", exit=None)
            else:
                rc = worker(job, directory)
                if os.getenv("FAKE_COLLECT") == "products" and not part:
                    (directory / "disc").unlink()
                    (directory / job["id"] / "merge-products.json").rename(directory / "saved-products")
                moved = directory / "hand-merge"
                move_part = os.environ.get("FAKE_MOVE_DURING_PART") and job["key"].startswith("mml-mergetests-")
                if (os.environ.get("FAKE_MOVE_MASTER_ONCE") or move_part) and not moved.exists():
                    subprocess.run(["git", "commit", "--allow-empty", "-qm", "hand merge"], cwd=job["repo"], check=True)
                    moved.touch()
                job.update(state="failed" if rc else "done", exit=rc, active=False)
            path.write_text(json.dumps(job))
        return int(job["state"] != "done")
    if os.environ.get("FAKE_REFUSE"):
        if os.getenv("FAKE_DOWN"):
            (directory / "disc").unlink(missing_ok=True)
        print(os.environ["FAKE_REFUSE"])
        return int(os.getenv("FAKE_EXIT", "2"))
    rev = argv[0]
    split = argv.index("--")
    opts = argv[1:split]
    key = opts[opts.index("--key") + 1]
    fault = ""
    if key.startswith("mml-mergetests-"):
        index = opts[opts.index("-n") + 1].split("-part")[-1]
        fault = os.getenv("FAKE_PART_" + index)
        if fault in ("refuse", "healthy", "conflict"):
            if fault != "healthy":
                (directory / "disc").unlink(missing_ok=True)
            print(OUTAGE)
            return 3 if fault == "conflict" else 2
    job_id = "261202-000000-" + hashlib.sha256(key.encode()).hexdigest()[:6]
    path = directory / (job_id + ".json")
    cwd = opts[opts.index("-C") + 1] if "-C" in opts else os.getcwd()
    command = argv[split + 1:]
    if path.exists():
        old = json.loads(path.read_text())
        if (old["cwd"], old["options"], old["command"]) != (cwd, opts, command):
            print("key already used with a different submit")
            return 3
    else:
        common = subprocess.check_output(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], text=True)
        repo = str(Path(common.strip()).parent)
        env = dict(opts[i + 1].split("=", 1) for i, opt in enumerate(opts) if opt == "-e")
        path.write_text(json.dumps(dict(id=job_id, key=key, state="queued", active=True, repo=repo, cwd=cwd, rev=rev, options=opts,
                                        cpus=opts[opts.index("-c") + 1], env=env, command=command)))
    if fault == "hang" or (os.getenv("BUILD_HANG") and not key.startswith("mml-mergetests-")):
        # The scheduler has persisted the key, but its client never prints an ID.
        import runpy
        sys.path.insert(0, str(ROOT / "tools/mjs"))
        timed_submit = runpy.run_path(str(ROOT / "tools/mjs/run.py"))["timed_submit"]
        run = subprocess.run
        subprocess.run = lambda *a, **kw: run(*a, **dict(kw, timeout=1))
        return timed_submit([sys.executable, "-c", "import time; time.sleep(60)"], True)[0]
    if os.getenv("FAKE_REPLY") == "empty" or fault == "empty":
        return 0
    if os.getenv("FAKE_REPLY") == "duplicate":
        print(job_id)
    print(job_id)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
