#!/usr/bin/env python3
"""Run the Windows game and inspect the launcher in the logged-on desktop through MJS."""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import run_remote as rr  # noqa: E402

ROOT = rr.ROOT
OUT = ROOT / "build" / "winwindow"
FIRST_LOOK = Path(__file__).resolve().parent / "first_look.bat"
LOG_LINE = re.compile(r"^pc_game: (video=|audio=|audio: |joystick|gamepad|dumped|frames|setup error|fullscreen)")
# lists the top-level windows of the pc_game.exe processes under the folder (EnumWindows sees only the caller's desktop, so this
# runs as an interactive task in the user's session too)
PROBE_PS1 = r'''param([int]$Seconds)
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
$ErrorActionPreference = "Stop"
$p = Start-Process -PassThru -FilePath ".\bin\pc_game.exe" -ArgumentList "--launcher --no-card1 --no-card2 --chd disks/MEGAMAN_LEGENDS.chd" -RedirectStandardOutput "build\launcher.out" -RedirectStandardError "build\launcher.err"
try {
    Start-Sleep -Seconds $Seconds
    if ($p.HasExited) { throw "launcher exited before probe" }
    [W]::Of([uint32]$p.Id)
} finally {
    if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
}
'''


def run_game(wdir, frames, vblanks, inputs):
    dumps = " ".join(f"--dump-frame {v} build/winwindow_{v}.png" for v in vblanks)
    args = f"--play --no-launcher --no-card1 --no-card2 --chd disks/MEGAMAN_LEGENDS.chd --frames {frames} {dumps}"
    outputs = {f'build/winwindow_{v}.png': OUT / f'windows_{v}.png' for v in vblanks}
    rc, log = rr.win.step('window', wdir, [f'set HOME={wdir}\\home', fr'bin\pc_game.exe {args}'],
                          inputs=inputs, outputs=outputs, desktop=True, memory='2G', limit='30m')
    for line in log:
        if LOG_LINE.match(line):
            print(line)
    failed = rc or int(not all(any(ln.startswith('pc_game: ' + k + '=') for ln in log) for k in ('video', 'audio')))
    linux = ROOT / "build" / "pc" / "pc_game"
    if not linux.is_file():
        print("win_window: build/pc/pc_game is missing (make pc): no Linux dumps to compare")
        return 1
    local = [str(linux), "--play", "--headless", "--no-card1", "--no-card2", "--no-audio", "--chd", str(rr.DISC),
             *[a for v in vblanks for a in ("--dump-frame", str(v), str(OUT / f"linux_{v}.png"))], "--exit-after-dumps"]
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    for v in vblanks:
        (OUT / f'linux_{v}.png').unlink(missing_ok=True)
    lp = subprocess.run(local, cwd=ROOT, env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=1800)
    print(f"$ {' '.join(local)}  (exit {lp.returncode})")
    for v in vblanks:
        mine, theirs = OUT / f"linux_{v}.png", OUT / f"windows_{v}.png"
        got = rc == 0 and theirs.is_file()
        same = lp.returncode == 0 and got and mine.is_file() and mine.read_bytes() == theirs.read_bytes()
        print(f"win_window: vblank {v}: {'IDENTICAL' if same else 'DIFFER' if got else 'MISSING'} (Windows window vs Linux headless dump)")
        failed |= not same
    return failed


def run_launcher(wdir, seconds, inputs):
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        probe = Path(tmp) / 'probe.ps1'
        probe.write_text(PROBE_PS1)
        rc, log = rr.win.step('launcher', wdir, [f'set HOME={wdir}\\home',
                              f'powershell -NoProfile -ExecutionPolicy Bypass -File probe.ps1 {seconds}'],
                              inputs={**inputs, 'probe.ps1': probe}, desktop=True, memory='2G', limit=f'{seconds + 120}s')
    print('\n'.join(log))
    seen = any('visible=True' in line and 'class=SDL_app' in line for line in log)
    print(f'win_window: launcher window {"SHOWN" if seen else "NOT SEEN"}')
    return rc or int(not seen)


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
    if any(v < 0 or v >= args.frames for v in vblanks) or args.launcher_seconds < 0:
        ap.error("invalid dump vblank or launcher duration")
    wdir = rr.target(args)
    OUT.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        p = subprocess.run(["nice", "ninja", "-f", str(rr.BUILD / "build.ninja"), "-j16"], cwd=ROOT, stdin=subprocess.DEVNULL)
        if p.returncode != 0:
            sys.exit(2)
    files = sorted(rr.BUILD.glob("*.exe")) + sorted(rr.BUILD.glob("LICENSE.*.txt"))
    if not any(f.name == "pc_game.exe" for f in files):
        raise rr.win.SetupError("win_window: no build/win/pc_game.exe")
    inputs = {'bin/' + f.name: f for f in files}
    inputs.update({'disks/' + rr.DISC.name: rr.DISC, 'first_look.bat': FIRST_LOOK})
    failed = 0
    if not args.no_game:
        failed += run_game(wdir, args.frames, vblanks, inputs)
    if not args.no_launcher:
        failed += run_launcher(wdir, args.launcher_seconds, {} if not args.no_game and not failed else inputs)
    if args.no_game and args.no_launcher:
        failed, _ = rr.win.step('first-look', wdir, ['exit /b 0'], inputs=inputs)
    print(f"win_window: {'all passed' if failed == 0 else f'{failed} failed'}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.SubprocessError, rr.win.SetupError) as exc:
        print(f'win_window: {exc}', file=sys.stderr)
        sys.exit(2)
