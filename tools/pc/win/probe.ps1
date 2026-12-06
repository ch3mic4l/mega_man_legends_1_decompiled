param([int]$Seconds)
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
