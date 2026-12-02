#!/usr/bin/env python3
"""Build the Windows programs, copy them to a Windows PC over ssh and run them there natively (docs/pc-windows.md).

    .venv/bin/python tools/pc/win/run_remote.py [--no-build | --farm] [--tests] [--game] [--paths] [--release [--dump V]] [--frames N] [--dir C:\\MML1\\mml]

The PC is `user@host` from the environment variable MML_WIN_HOST, else `host:` (and optional `user:`, `dir:`) in
config/local/win.local.yaml (gitignored): the address is never written into a tracked file. The PC needs Windows' OpenSSH server
with key login (BatchMode: no password prompt). Steps:

  1. (unless --no-build) `ninja -f build/win/build.ninja` (configure it first: tools/pc/win/configure_win.py); with --farm instead:
     delete build/win/pc_*.exe, build the Windows programs on the farm with its MinGW-w64 (`tools/pc/pc_farm_build.py --win-check
     --repo-root /MML1/mml-x` for --dir C:\\MML1\\mml-x: no local MinGW or build/win needed, only `make`'s build/us) and fetch them into
     build/win (its `pc-farm-build: PASS (...)` line is printed; anything else is a setup error);
  2. make DIR\\bin and DIR\\build on the PC and copy build/win/*.exe to DIR\\bin;
  3. --tests (the default when neither is given): run every program in TESTS from DIR and print its own PASS/FAIL line and named
     skips; xatest produces the synthetic input used by xaplay. CD/XA/data diagnostic tools require separate input-driven commands;
  4. --game: copy the disc (disks/us/MEGAMAN_LEGENDS.chd, read only; skipped when the PC's copy has the same size) to DIR\\disks, run
     `pc_game.exe --play --headless --no-card1 --no-card2 --no-audio --frames N --ramhash build\\winrun.hash` there with SDL's dummy
     drivers, run build/pc/pc_game the same way here, and compare the two ramhash logs byte for byte;
  5. --release (m7-relpath1fix1): build/win/release/pc_game.exe in DIR\\release with the disc beside it, run from DIR with no root or
     disc option (its root is its own folder); its relative --ramhash and --dump-frame files must be in release\\build and equal Linux's.

Each run prints the exact remote command. Exit 0 when every program passed (and the logs are identical); 1 when one failed; 2 on a
setup error (no host, no build, ssh unreachable).
"""
import argparse
import os
import re
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
LOCAL_CONFIG = ROOT / "config" / "local" / "win.local.yaml"
BUILD = ROOT / "build" / "win"
DISC = ROOT / "disks" / "us" / "MEGAMAN_LEGENDS.chd"
TESTS = ["pc_selftest", "pc_threadtest", "pc_gtetest", "pc_datatest", "pc_sputest", "pc_backtracetest"]
# wintests1: automated tests and the synthetic XA player (after xatest creates its input).
TESTS += ["pc_gputest", "pc_gpusoft", "pc_cdtest", "pc_xatest", "pc_padtest",
          "pc_libgtetest", "pc_sndtest", "pc_padinput", "pc_videotest",
          "pc_xaplay", "pc_winpathstest"]
DEFAULT_DIR = "C:\\MML1\\mml"
DEFAULT_FRAMES = 3000
FARM_BUILD = ROOT / "tools" / "pc" / "pc_farm_build.py"
SSH_OPTS = ["-o", "BatchMode=yes", "-o", "ConnectTimeout=20"]
RESULT = re.compile(r"^pc-\w+: (PASS|FAIL)")
# OpenSSH's notices about the PC's older server (key exchange) are not program output
SSH_NOISE = re.compile(r"post-quantum|vulnerable|upgraded|openssh\.com")
SAFE_DIR = re.compile(r"^[A-Za-z]:\\[A-Za-z0-9_\\.-]*$")


def die(message):
    print(message, file=sys.stderr)
    sys.exit(2)


def read_local_config(path):
    """The flat `key: value` lines of config/local/win.local.yaml (no YAML library needed for three keys)."""
    out = {}
    if path.is_file():
        for line in path.read_text().splitlines():
            m = re.match(r"^\s*(host|user|dir)\s*:\s*(\S+)\s*$", line)
            if m:
                out[m.group(1)] = m.group(2).strip("'\"")
    return out


def target(args):
    env = os.environ.get("MML_WIN_HOST", "").strip()
    cfg = read_local_config(LOCAL_CONFIG)
    if env:
        dest = env
    elif "host" in cfg:
        dest = f"{cfg['user']}@{cfg['host']}" if "user" in cfg else cfg["host"]
    else:
        die(f"run_remote: no PC: set MML_WIN_HOST=user@host or write host: (and user:) in {LOCAL_CONFIG.relative_to(ROOT)}")
    wdir = args.dir or cfg.get("dir") or DEFAULT_DIR
    if not SAFE_DIR.match(wdir):
        die(f"run_remote: --dir must be a plain drive path such as {DEFAULT_DIR} (got {wdir!r})")
    return dest, wdir


def ssh(dest, command, check=True):
    """Runs one cmd.exe command line on the PC; returns (exit code, output lines without OpenSSH's notices)."""
    p = subprocess.run(["ssh", *SSH_OPTS, dest, command], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace")
    lines = [ln for ln in (p.stdout + p.stderr).splitlines() if not SSH_NOISE.search(ln)]
    if check and p.returncode == 255:
        die(f"run_remote: ssh to {dest} failed: {' '.join(lines[-3:])}")
    return p.returncode, lines


def scp(dest, sources, remote):
    p = subprocess.run(["scp", "-q", *SSH_OPTS, *map(str, sources), f"{dest}:{remote}"], stdin=subprocess.DEVNULL, capture_output=True, text=True)
    if p.returncode != 0:
        die(f"run_remote: scp to {dest}:{remote} failed: {p.stderr.strip()[-300:]}")


def fetch(dest, remote, local):
    p = subprocess.run(["scp", "-q", *SSH_OPTS, f"{dest}:{remote}", str(local)], stdin=subprocess.DEVNULL, capture_output=True, text=True)
    return p.returncode == 0


def repo_root(wdir):
    """The programs' PC_REPO_ROOT for the folder `wdir` on the PC: C:\\MML1\\mml-x -> /MML1/mml-x (win_check.sh's MML_WIN_DIR rule)."""
    return wdir[2:].replace("\\", "/") or "/"


def farm_build(wdir):
    """--farm: the Windows programs built on the farm for `wdir` and fetched into build/win (old pc_*.exe deleted first, so only the
    fetched ones are copied). Dies (exit 2) unless pc_farm_build.py prints its PASS line."""
    for old in BUILD.glob("pc_*.exe"):
        old.unlink()
    command = [sys.executable, str(FARM_BUILD), "--win-check", "--repo-root", repo_root(wdir)]
    print(f"$ {' '.join(shlex.quote(a) for a in command)}", flush=True)
    p = subprocess.run(command, cwd=ROOT, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, text=True, errors="replace")
    verdict = [ln for ln in p.stdout.splitlines() if ln.startswith("pc-farm-build:")]
    for ln in verdict:
        print(f"  {ln}")
    if p.returncode != 0 or not verdict or not verdict[-1].startswith("pc-farm-build: PASS"):
        die(f"run_remote: the farm build failed (exit {p.returncode}): {verdict[-1] if verdict else p.stdout.strip()[-300:]}")


def run_tests(dest, wdir):
    failed = 0
    for name in TESTS:
        # cmd.exe reads the synthetic player arguments produced by pc_xatest.
        invocation = f"bin\\{name}.exe"
        if name == "pc_xaplay":
            invocation = f'for /f "usebackq delims=" %A in ("build\\pc\\xatest-work\\play.args") do @bin\\{name}.exe --dummy %A'
        command = (f"cd /d {wdir} && set MML_TMPDIR={wdir}\\build&& "
                   f"set SDL_VIDEO_DRIVER=&& set SDL_AUDIO_DRIVER=&& {invocation}")
        rc, lines = ssh(dest, command)
        prefix = "pc-winpaths:" if name == "pc_winpathstest" else name.replace("_", "-") + ":"
        result = [ln for ln in lines if ln.startswith(prefix) and RESULT.match(ln)]
        print(f"$ ssh {dest} \"{command}\"  (exit {rc})")
        if name == "pc_backtracetest":
            for ln in lines:
                if ln.lstrip().startswith("from:"):
                    print(ln)
        for ln in (result or lines[-3:]) + [ln for ln in lines if "SKIP" in ln]:
            print(f"  {ln}")
        if rc != 0 or not result or "PASS" not in result[0]:
            failed += 1
            for ln in [ln for ln in lines if "FAILED" in ln]:
                print(f"  {ln}")
    return failed


def run_game(dest, wdir, frames):
    rc, lines = ssh(dest, f"if exist {wdir}\\disks\\MEGAMAN_LEGENDS.chd for %F in ({wdir}\\disks\\MEGAMAN_LEGENDS.chd) do @echo %~zF")
    size = DISC.stat().st_size
    if not (lines and lines[-1].strip() == str(size)):
        print(f"run_remote: copying the disc ({size:,} bytes) to {wdir}\\disks")
        ssh(dest, f"if not exist {wdir}\\disks mkdir {wdir}\\disks")
        scp(dest, [DISC], f"{wdir.replace(chr(92), '/')}/disks/")
    opts = f"--play --headless --no-card1 --no-card2 --no-audio --frames {frames}"
    command = (f"cd /d {wdir} && del /q build\\winrun.hash 2>nul & set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& "
               f"bin\\pc_game.exe {opts} --data-root {wdir} --chd disks/MEGAMAN_LEGENDS.chd --ramhash build/winrun.hash")
    rc, lines = ssh(dest, command)
    print(f"$ ssh {dest} \"{command}\"  (exit {rc})")
    for ln in [ln for ln in lines if ln.startswith("pc_game:")][-3:]:
        print(f"  {ln[:240]}")
    linux = ROOT / "build" / "pc" / "pc_game"
    if not linux.is_file():
        print("run_remote: build/pc/pc_game is missing (make pc): no Linux log to compare")
        return 1
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as tmp:
        mine, theirs = Path(tmp) / "linux.hash", Path(tmp) / "win.hash"
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        local = [str(linux), *shlex.split(opts), "--chd", str(DISC), "--ramhash", str(mine)]
        lp = subprocess.run(local, cwd=ROOT, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=1800)
        print(f"$ {' '.join(shlex.quote(a) for a in local)}  (exit {lp.returncode})")
        if rc != 0 or lp.returncode != 0 or not fetch(dest, f"{wdir.replace(chr(92), '/')}/build/winrun.hash", theirs):
            print("run_remote: pc_game: a run failed or its log could not be fetched")
            return 1
        same = mine.read_bytes() == theirs.read_bytes()
        n = len(re.findall(r'"kind":', mine.read_text()))
        print(f"run_remote: pc_game ramhash logs ({n} checkpoints; --frames {frames}, the ramhash stop rule may end it sooner): {'IDENTICAL' if same else 'DIFFER'} (Windows vs Linux)")
        return 0 if same else 1



def run_paths(dest, wdir, frames):
    """winpaths1: relocated portable/default and explicit roots, plus native filesystem controls."""
    portable = wdir + "\\portable"
    remote = portable.replace("\\", "/")
    rc, lines = ssh(dest, f"if not exist {portable}\\disks\\us mkdir {portable}\\disks\\us & "
                         f"if not exist {portable}\\build mkdir {portable}\\build & "
                         f"copy /y {wdir}\\bin\\pc_game.exe {portable}\\pc_game.exe >nul")
    if rc != 0:
        print("run_remote: portable setup failed:", lines)
        return 1
    rc, lines = ssh(dest, f"if exist {portable}\\disks\\us\\MEGAMAN_LEGENDS.chd "
                         f"for %F in ({portable}\\disks\\us\\MEGAMAN_LEGENDS.chd) do @echo %~zF")
    if not lines or lines[-1].strip() != str(DISC.stat().st_size):
        scp(dest, [DISC], remote + "/disks/us/")
    failed = 0
    env_clear = "set XDG_CONFIG_HOME=&& set XDG_DATA_HOME=&& "
    for home in (wdir.replace("\\", "/") + "/home", ""):
        command = f"cd /d {wdir} && {env_clear}set HOME={home}&& bin\\pc_winpathstest.exe"
        rc, lines = ssh(dest, command)
        print(f'$ ssh {dest} "{command}"  (exit {rc})')
        for ln in lines:
            print("  " + ln)
        failed += int(rc != 0 or not any(ln.startswith("pc-winpaths: PASS") for ln in lines))
    opts = f"--play --headless --no-card1 --no-card2 --no-audio --frames {frames}"
    scratch = Path.home() / ".cache" / "mml-tmp" / "winpaths1"
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as tmp:
        mine = Path(tmp) / "linux.hash"
        local = [str(ROOT / "build/pc/pc_game"), *shlex.split(opts), "--chd", str(DISC), "--ramhash", str(mine)]
        # Linux confines output to ROOT/build: collect its bytes there and remove only our unique file.
        import uuid
        local_hash = ROOT / "build" / ("winpaths1-" + uuid.uuid4().hex + ".hash")
        local[-1] = str(local_hash)
        try:
            lp = subprocess.run(local, cwd=ROOT, env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"),
                                stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=1800)
            print(f"$ {' '.join(shlex.quote(a) for a in local)}  (exit {lp.returncode})")
            if lp.returncode != 0 or not local_hash.is_file():
                print(lp.stderr[-1500:])
                return failed + 1
            mine.write_bytes(local_hash.read_bytes())
        finally:
            local_hash.unlink(missing_ok=True)
        # The first run has HOME unset and discovers the disc beside its relocated executable.
        # The second leaves the executable in bin/ and supplies the portable directory explicitly.
        for label, exe, root_option, home in (
            ("portable", portable + "\\pc_game.exe", "", ""),
            ("explicit", wdir + "\\bin\\pc_game.exe", f" --data-root {portable}", wdir.replace("\\", "/") + "/home"),
        ):
            command = (f"cd /d {wdir} && {env_clear}set HOME={home}&& set SDL_VIDEO_DRIVER=dummy&& "
                       f"set SDL_AUDIO_DRIVER=dummy&& {exe} {opts}{root_option} --ramhash build/{label}.hash")
            rc, lines = ssh(dest, command)
            print(f'$ ssh {dest} "{command}"  (exit {rc})')
            for ln in lines:
                if ln.startswith("pc_game:"):
                    print("  " + ln)
            theirs = Path(tmp) / (label + ".hash")
            same = rc == 0 and fetch(dest, remote + f"/build/{label}.hash", theirs) and mine.read_bytes() == theirs.read_bytes()
            print(f"run_remote: {label} ramhash vs Linux: {'IDENTICAL' if same else 'FAIL'} (--frames {frames})")
            failed += int(not same)
    return failed

def run_release(dest, wdir, frames, dump):
    """m7-relpath1fix1 (RP-Q2 (b)): the release build/win/release/pc_game.exe (-DPC_RELEASE, no PC_REPO_ROOT, no debug sections) in its
    own folder DIR\\release with the disc in release\\disks\\us, run from DIR (another working folder) with no --data-root, --cue or --chd:
    its root is its own folder, a drive-letter path. A headless title run writes --ramhash and one --dump-frame, both relative, so they
    must land in release\\build; the log and the frame are compared byte for byte with Linux's developer pc_game run the same way."""
    folder = wdir + "\\release"
    remote = folder.replace("\\", "/")
    exe = BUILD / "release" / "pc_game.exe"
    if not exe.is_file():
        print("run_remote: build/win/release/pc_game.exe is missing (ninja -f build/win/build.ninja)")
        return 1
    rc, lines = ssh(dest, f"if not exist {folder}\\disks\\us mkdir {folder}\\disks\\us & if not exist {folder}\\build mkdir {folder}\\build & "
                         f"del /q {folder}\\build\\release.hash {folder}\\build\\release.frame 2>nul & "
                         f"if exist {folder}\\disks\\us\\MEGAMAN_LEGENDS.chd for %F in ({folder}\\disks\\us\\MEGAMAN_LEGENDS.chd) do @echo %~zF")
    if not lines or lines[-1].strip() != str(DISC.stat().st_size):
        scp(dest, [DISC], remote + "/disks/us/")
    scp(dest, [exe], remote + "/")
    opts = f"--play --headless --no-card1 --no-card2 --no-audio --frames {frames}"
    outs = f"--ramhash build/release.hash --dump-frame {dump} build/release.frame"
    command = (f"cd /d {wdir} && set XDG_CONFIG_HOME=&& set XDG_DATA_HOME=&& set HOME={wdir.replace(chr(92), '/')}/home&& "
               f"set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& {folder}\\pc_game.exe {opts} {outs}")
    rc, lines = ssh(dest, command)
    print(f'$ ssh {dest} "{command}"  (exit {rc})')
    for ln in lines:
        if ln.startswith("pc_game:"):
            print("  " + ln[:240])
    import uuid
    tag = "relpath1fix1-" + uuid.uuid4().hex
    local_hash, local_frame = ROOT / "build" / f"{tag}.hash", ROOT / "build" / f"{tag}.frame"
    local = [str(ROOT / "build/pc/pc_game"), *shlex.split(opts), "--chd", str(DISC), "--ramhash", str(local_hash),
             "--dump-frame", str(dump), str(local_frame)]
    try:
        lp = subprocess.run(local, cwd=ROOT, env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"),
                            stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=1800)
        print(f"$ {' '.join(shlex.quote(a) for a in local)}  (exit {lp.returncode})")
        if lp.returncode != 0 or not local_hash.is_file() or not local_frame.is_file():
            print(lp.stderr[-1500:])
            return 1
        failed = 0
        with tempfile.TemporaryDirectory(dir=ROOT / "build") as tmp:
            for name, mine in (("release.hash", local_hash), ("release.frame", local_frame)):
                theirs = Path(tmp) / name
                got = rc == 0 and fetch(dest, f"{remote}/build/{name}", theirs)
                same = got and mine.read_bytes() == theirs.read_bytes()
                print(f"run_remote: release {name} ({folder}\\build\\{name}, {theirs.stat().st_size if got else 0} bytes) vs Linux: "
                      f"{'IDENTICAL' if same else ('DIFFER' if got else 'MISSING')} (--frames {frames}, --dump-frame {dump})")
                failed += int(not same)
        return failed
    finally:
        local_hash.unlink(missing_ok=True)
        local_frame.unlink(missing_ok=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    build = ap.add_mutually_exclusive_group()
    build.add_argument("--no-build", action="store_true", help="copy build/win as it is")
    build.add_argument("--farm", action="store_true", help="build the programs on the farm (pc_farm_build.py --win-check) and fetch them, "
                       "instead of the local ninja build")
    ap.add_argument("--tests", action="store_true", help="run all configured Windows test programs (the default)")
    ap.add_argument("--paths", action="store_true", help="native path controls and two relocated title runs compared with Linux")
    ap.add_argument("--game", action="store_true", help="run pc_game.exe headless and compare its ramhash log with Linux's")
    ap.add_argument("--release", action="store_true", help="the release pc_game.exe from its own folder (DIR\\release): root = its folder; "
                    "ramhash and one frame dump compared with Linux (m7-relpath1fix1)")
    ap.add_argument("--dump", type=int, default=300, help="--release: the vblank of the frame dump (default 300)")
    ap.add_argument("--frames", type=int, default=DEFAULT_FRAMES, help=f"pc_game frames (default {DEFAULT_FRAMES})")
    ap.add_argument("--dir", help=f"the working folder on the PC (default {DEFAULT_DIR}, or dir: in the local config)")
    args = ap.parse_args(argv)
    if not args.tests and not args.game and not args.paths and not args.release:
        args.tests = True
    dest, wdir = target(args)
    if args.farm:
        BUILD.mkdir(parents=True, exist_ok=True)
        farm_build(wdir)
    elif not (BUILD / "build.ninja").is_file():
        die("run_remote: build/win/build.ninja is missing: run tools/pc/win/configure_win.py first (docs/pc-windows.md)")
    elif not args.no_build:
        p = subprocess.run(["nice", "ninja", "-f", str(BUILD / "build.ninja"), "-j16"], cwd=ROOT, stdin=subprocess.DEVNULL)
        if p.returncode != 0:
            sys.exit(2)
    exes = sorted(BUILD.glob("*.exe"))
    if not exes:
        die("run_remote: no build/win/*.exe")
    ssh(dest, f"if not exist {wdir}\\bin mkdir {wdir}\\bin & if not exist {wdir}\\build mkdir {wdir}\\build")
    scp(dest, exes, f"{wdir.replace(chr(92), '/')}/bin/")
    print(f"run_remote: copied {len(exes)} programs to {dest}:{wdir}\\bin")
    failed = run_tests(dest, wdir) if args.tests else 0
    if args.game:
        failed += run_game(dest, wdir, args.frames)
    if args.paths:
        failed += run_paths(dest, wdir, args.frames)
    if args.release:
        failed += run_release(dest, wdir, args.frames, args.dump)
    print(f"run_remote: {'all passed' if failed == 0 else f'{failed} failed'}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
