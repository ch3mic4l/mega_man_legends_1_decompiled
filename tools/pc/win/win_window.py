#!/usr/bin/env python3
"""Run pc_game.exe in a real window on the Windows PC, in the logged-on user's session (m7-winwindow1, docs/pc-windows.md).

    .venv/bin/python tools/pc/win/win_window.py --dir C:\\MML1\\mml-winwindow1 [--no-build] [--frames N] [--dump V,V,...]
                                                [--launcher-seconds S] [--no-game] [--no-launcher]

An ssh session on Windows runs in a service session with no desktop, so this script starts the programs through a scheduled task
that runs interactively (`schtasks /Create ... /IT`) as the ssh user, in that user's desktop session; the task is deleted afterwards.
The user must be logged on (`query user` is printed; with no active session the runs are skipped, exit 2). The PC and the folder
are run_remote.py's (MML_WIN_HOST or config/local/win.local.yaml; --dir). pc_game.exe's PC_REPO_ROOT must be the folder (the frame
dumps must lie under its build\\): configure with `configure_win.py --repo-root /MML1/mml-winwindow1` for C:\\MML1\\mml-winwindow1.

  1. (unless --no-build) ninja -f build/win/build.ninja; copy build/win/*.exe and LICENSE.imgui.txt to DIR\\bin, the disc to DIR\\disks
     (when the PC's copy differs in size), and first_look.bat (tools/pc/win/first_look.bat, CRLF) to DIR;
  2. the game (unless --no-game): `pc_game.exe --play --no-launcher --no-card1 --no-card2 --frames N --dump-frame V build/winwindow_V.png
     ...` windowed with SDL's default drivers (Windows: video `windows`, audio `wasapi`); prints its `pc_game:` log lines (the driver,
     audio device, joystick and gamepad lines, the audio summary), fetches the dumps into build/winwindow/ and compares each with
     Linux's build/pc/pc_game headless dump at the same vblank, byte for byte;
  3. the launcher (unless --no-launcher): `pc_game.exe --launcher ...`; after S seconds a second interactive task lists the
     process's top-level windows (title, class, size, visible) from inside the session, then the script stops that process (by its
     path under DIR only).

HOME is set to DIR\\home for both runs, so the player config is written there, not in the user's profile. Exit 0 when the window run
exited 0, named its video and audio drivers, every dump was identical to Linux's, and the launcher showed a visible window; 1 when one
of those failed; 2 on a setup error.
"""
import argparse
import os
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import run_remote as rr  # noqa: E402

ROOT = rr.ROOT
OUT = ROOT / "build" / "winwindow"
FIRST_LOOK = Path(__file__).resolve().parent / "first_look.bat"
LOG_LINE = re.compile(r"^pc_game: (video=|audio=|audio: |joystick|gamepad|dumped|frames|setup error|fullscreen)")
# lists the top-level windows of the pc_game.exe processes under the folder (EnumWindows sees only the caller's desktop, so this
# runs as an interactive task in the user's session too)
PROBE_PS1 = r'''param([string]$Dir)
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public static class W {
  delegate bool CB(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(CB cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  public struct RECT { public int L, T, R, B; }
  public static List<string> Of(uint want) {
    var o = new List<string>();
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p);
      if (p == want) { var t = new StringBuilder(256); var c = new StringBuilder(256); RECT r;
        GetWindowText(h, t, 256); GetClassName(h, c, 256); GetWindowRect(h, out r);
        o.Add(String.Format("window title=\"{0}\" class={1} size={2}x{3} visible={4}", t, c, r.R - r.L, r.B - r.T, IsWindowVisible(h))); }
      return true; }, IntPtr.Zero);
    return o;
  }
}
"@
$p = Get-Process pc_game -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$Dir\*" }
foreach ($q in $p) { "pid=$($q.Id) session=$($q.SessionId)"; [W]::Of([uint32]$q.Id) }
'''


def crlf(text):
    return text.replace("\r\n", "\n").replace("\n", "\r\n")


def put_text(dest, wdir, name, text):
    """Writes one text file into DIR on the PC (through a local file under build/winwindow and scp)."""
    local = OUT / name
    local.write_bytes(text.encode())
    rr.scp(dest, [local], f"{wdir.replace(chr(92), '/')}/{name}")


def interactive(dest, wdir, task, bat):
    """Creates (or replaces) the interactive task TASK that runs DIR\\BAT in the user's session, and starts it."""
    rc, lines = rr.ssh(dest, f"schtasks /Create /TN {task} /TR {wdir}\\{bat} /SC ONCE /ST 00:00 /IT /F >nul 2>&1 && schtasks /Run /TN {task}")
    print(f"$ ssh {dest} \"schtasks /Create /TN {task} /TR {wdir}\\{bat} /SC ONCE /ST 00:00 /IT /F && schtasks /Run /TN {task}\"  (exit {rc})")
    return rc == 0


def wait_for(dest, path, seconds):
    """Waits (on the PC, one ssh call) until PATH exists; returns its text, or None after SECONDS."""
    ps = (f"$t=0; while(-not (Test-Path {path}) -and $t -lt {seconds}){{Start-Sleep 2; $t+=2}}; "
          f"if (Test-Path {path}) {{ Get-Content {path} }} else {{ 'TIMEOUT' }}")
    _, lines = rr.ssh(dest, f'powershell -NoProfile -Command "{ps}"')
    text = "\n".join(lines).strip()
    return None if text.endswith("TIMEOUT") else text


def stop_mine(dest, wdir):
    ps = (f"Get-Process pc_game -ErrorAction SilentlyContinue | Where-Object {{ $_.Path -like '{wdir}\\*' }} | "
          f"ForEach-Object {{ 'stopped pid ' + $_.Id; Stop-Process -Id $_.Id }}")
    _, lines = rr.ssh(dest, f'powershell -NoProfile -Command "{ps}"')
    return lines


def run_game(dest, wdir, task, frames, vblanks):
    dumps = " ".join(f"--dump-frame {v} build/winwindow_{v}.png" for v in vblanks)
    args = f"--play --no-launcher --no-card1 --no-card2 --chd disks/MEGAMAN_LEGENDS.chd --frames {frames} {dumps}"
    put_text(dest, wdir, "winwindow_game.bat", crlf(
        f"@echo off\ncd /d {wdir}\nif not exist home mkdir home\nset HOME={wdir}\\home\n"
        f"bin\\pc_game.exe {args} > build\\winwindow_game.log 2>&1\necho %ERRORLEVEL% > build\\winwindow_game.exit\n"))
    rr.ssh(dest, f"cd /d {wdir} && del /q build\\winwindow_game.exit build\\winwindow_*.png 2>nul")
    print(f"run (in the user's session): {wdir}\\bin\\pc_game.exe {args}")
    if not interactive(dest, wdir, task, "winwindow_game.bat"):
        return 1
    # from here the game may run on the user's desktop: unless it wrote its exit code, stop it (by its path under DIR) on every
    # way out, a timeout or an exception (m7-winwindow1fix1)
    code = None
    try:
        code = wait_for(dest, f"{wdir}\\build\\winwindow_game.exit", 60 + frames // 20)
        _, log = rr.ssh(dest, f"type {wdir}\\build\\winwindow_game.log")
        for ln in log:
            if LOG_LINE.match(ln):
                print(f"  {ln[:300]}")
        print(f"  exit code: {code if code is not None else 'none (timed out)'}")
    finally:
        if code is None:
            for ln in stop_mine(dest, wdir):
                print(f"  {ln}")
    failed = int(code != "0")
    drivers = [ln for ln in log if ln.startswith("pc_game: video=") or ln.startswith("pc_game: audio=")]
    if len(drivers) < 2:
        print("win_window: the run named no video and audio driver")
        failed = 1
    linux = ROOT / "build" / "pc" / "pc_game"
    if not linux.is_file():
        print("win_window: build/pc/pc_game is missing (make pc): no Linux dumps to compare")
        return 1
    local = [str(linux), "--play", "--headless", "--no-card1", "--no-card2", "--no-audio", "--chd", str(rr.DISC),
             *[a for v in vblanks for a in ("--dump-frame", str(v), str(OUT / f"linux_{v}.png"))], "--exit-after-dumps"]
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    lp = subprocess.run(local, cwd=ROOT, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=1800)
    print(f"$ {' '.join(local)}  (exit {lp.returncode})")
    for v in vblanks:
        mine, theirs = OUT / f"linux_{v}.png", OUT / f"windows_{v}.png"
        theirs.unlink(missing_ok=True)
        got = rr.fetch(dest, f"{wdir.replace(chr(92), '/')}/build/winwindow_{v}.png", theirs)
        same = got and mine.is_file() and mine.read_bytes() == theirs.read_bytes()
        print(f"win_window: vblank {v}: {'IDENTICAL' if same else 'DIFFER' if got else 'MISSING'} (Windows window vs Linux headless dump)")
        failed |= not same
    return failed


def run_launcher(dest, wdir, task, seconds):
    put_text(dest, wdir, "winwindow_launcher.bat", crlf(
        f"@echo off\ncd /d {wdir}\nif not exist home mkdir home\nset HOME={wdir}\\home\n"
        f"bin\\pc_game.exe --launcher --no-card1 --no-card2 --chd disks/MEGAMAN_LEGENDS.chd > build\\winwindow_launcher.log 2>&1\n"))
    put_text(dest, wdir, "winwindow_probe.ps1", crlf(PROBE_PS1))
    put_text(dest, wdir, "winwindow_probe.bat", crlf(
        f"@echo off\npowershell -NoProfile -ExecutionPolicy Bypass -File {wdir}\\winwindow_probe.ps1 -Dir {wdir} > {wdir}\\build\\winwindow_probe.tmp 2>&1\n"
        f"move /y {wdir}\\build\\winwindow_probe.tmp {wdir}\\build\\winwindow_probe.txt >nul\n"))
    rr.ssh(dest, f"cd /d {wdir} && del /q build\\winwindow_probe.txt 2>nul")
    print(f"run (in the user's session): {wdir}\\bin\\pc_game.exe --launcher --no-card1 --no-card2 --chd disks/MEGAMAN_LEGENDS.chd")
    if not interactive(dest, wdir, task, "winwindow_launcher.bat"):
        return 1
    # the launcher runs on the user's desktop from here: stop it (by its path under DIR) on every way out, a failed probe start, a
    # probe timeout or an exception (m7-winwindow1fix1)
    try:
        time.sleep(seconds)
        if not interactive(dest, wdir, task + "-probe", "winwindow_probe.bat"):
            return 1
        probe = wait_for(dest, f"{wdir}\\build\\winwindow_probe.txt", 60) or ""
        for ln in probe.splitlines():
            if ln.strip():
                print(f"  {ln}")
    finally:
        for ln in stop_mine(dest, wdir):
            print(f"  {ln}")
    _, log = rr.ssh(dest, f"type {wdir}\\build\\winwindow_launcher.log")
    for ln in log:
        if LOG_LINE.match(ln):
            print(f"  {ln[:300]}")
    seen = any("visible=True" in ln and "class=SDL_app" in ln for ln in probe.splitlines())
    print(f"win_window: launcher window {'SHOWN' if seen else 'NOT SEEN'}")
    return int(not seen)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--dir", help="the working folder on the PC (as run_remote.py's)")
    ap.add_argument("--no-build", action="store_true", help="copy build/win as it is")
    ap.add_argument("--frames", type=int, default=1300, help="frames of the window run (default 1300)")
    ap.add_argument("--dump", default="300,1200", help="vblanks to dump and compare with Linux (default 300,1200)")
    ap.add_argument("--launcher-seconds", type=int, default=12, help="seconds the launcher runs before its windows are listed (default 12)")
    ap.add_argument("--no-game", action="store_true", help="skip the window run")
    ap.add_argument("--no-launcher", action="store_true", help="skip the launcher run")
    args = ap.parse_args(argv)
    vblanks = [int(v) for v in args.dump.split(",") if v.strip()]
    if any(v >= args.frames for v in vblanks):
        rr.die("win_window: every --dump vblank must lie below --frames")
    dest, wdir = rr.target(args)
    # the scheduled tasks are named after the folder (mml-winwindow1 for C:\\MML1\\mml-winwindow1)
    task = re.sub(r"[^A-Za-z0-9_-]", "-", wdir.rstrip("\\").split("\\")[-1])
    OUT.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        p = subprocess.run(["nice", "ninja", "-f", str(rr.BUILD / "build.ninja"), "-j16"], cwd=ROOT, stdin=subprocess.DEVNULL)
        if p.returncode != 0:
            sys.exit(2)
    files = sorted(rr.BUILD.glob("*.exe")) + sorted(rr.BUILD.glob("LICENSE.*.txt"))
    if not any(f.name == "pc_game.exe" for f in files):
        rr.die("win_window: no build/win/pc_game.exe")
    _, users = rr.ssh(dest, "query user")
    print("\n".join(f"  {ln}" for ln in users))
    if not any(" Active " in f" {ln} " for ln in users[1:]):
        rr.die("win_window: no user is logged on to the PC (query user): a window needs the user's session")
    rr.ssh(dest, f"if not exist {wdir}\\bin mkdir {wdir}\\bin & if not exist {wdir}\\build mkdir {wdir}\\build & if not exist {wdir}\\disks mkdir {wdir}\\disks")
    rr.scp(dest, files, f"{wdir.replace(chr(92), '/')}/bin/")
    _, lines = rr.ssh(dest, f"if exist {wdir}\\disks\\MEGAMAN_LEGENDS.chd for %F in ({wdir}\\disks\\MEGAMAN_LEGENDS.chd) do @echo %~zF")
    if not (lines and lines[-1].strip() == str(rr.DISC.stat().st_size)):
        print(f"win_window: copying the disc to {wdir}\\disks")
        rr.scp(dest, [rr.DISC], f"{wdir.replace(chr(92), '/')}/disks/")
    put_text(dest, wdir, "first_look.bat", crlf(FIRST_LOOK.read_text()))
    print(f"win_window: copied {len(files)} files to {dest}:{wdir}\\bin and first_look.bat to {wdir}")
    failed = 0
    try:
        if not args.no_game:
            failed += run_game(dest, wdir, task, args.frames, vblanks)
        if not args.no_launcher:
            failed += run_launcher(dest, wdir, task, args.launcher_seconds)
    finally:
        rr.ssh(dest, f"schtasks /Delete /TN {task} /F >nul 2>&1 & schtasks /Delete /TN {task}-probe /F >nul 2>&1", check=False)
    print(f"win_window: {'all passed' if failed == 0 else f'{failed} failed'}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
