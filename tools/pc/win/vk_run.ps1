# The game on the Windows PC's screen with the Vulkan presenter and, as the control, without it (tools/pc/win/vk_run.py; m7-winvk20a). Runs in the
# logged-on desktop. For each of the two: start the game in a window, title, menu, New Game, first room; at each of the three a picture of
# the window and one of the full screen (F11), each after $Seconds; then in the room three window sizes, minimise and restore; then the window
# is closed as with its X. The program lies in a folder with letters outside every western code page, and its settings go there too, so the
# user's own are never opened. ASCII source: such letters are written as [char]0x.. .
# The current folder is the task folder. Pictures and logs go into build\vkrun.zip. Prints one "vkrun: RUN: NAME: ok|FAIL" line per check and a
# last PASS/FAIL line.
param([int]$Seconds = 5, [string]$Disc = 'disks\MEGAMAN_LEGENDS.chd', [Parameter(Mandatory)][string]$Options)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public static class Win {
  delegate bool CB(IntPtr h, IntPtr l);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
  [DllImport("user32.dll")] static extern bool EnumWindows(CB cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int how);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint flags);
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern int GetSystemMetrics(int i);
  public static IntPtr Of(uint want) {
    IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p);
      if (p == want && IsWindowVisible(h)) { var c = new StringBuilder(256); GetClassName(h, c, 256);
        if (c.ToString() == "SDL_app") { found = h; return false; } }
      return true; }, IntPtr.Zero);
    return found;
  }
  // x, y, width and height of the drawn area on the screen
  public static int[] Client(IntPtr h) {
    RECT r; POINT p = new POINT(); GetClientRect(h, out r); ClientToScreen(h, ref p);
    return new int[] { p.X, p.Y, r.R, r.B };
  }
  public static int[] Screen() { return new int[] { GetSystemMetrics(0), GetSystemMetrics(1) }; }
  // above every other window, so that a picture of the screen shows it
  public static void Top(IntPtr h) { SetWindowPos(h, new IntPtr(-1), 0, 0, 0, 0, 0x13); SetForegroundWindow(h); }
  // the drawn area becomes w x h
  public static void Size(IntPtr h, int w, int hh) {
    RECT a, b; GetWindowRect(h, out a); GetClientRect(h, out b);
    SetWindowPos(h, IntPtr.Zero, 0, 0, a.R - a.L - b.R + w, a.B - a.T - b.B + hh, 0x16);
  }
  // a key by its scan code, down for 100 ms, straight to the window: no focus needed
  public static void Key(IntPtr h, int vk, int scan) {
    PostMessage(h, 0x100, new IntPtr(vk), new IntPtr(1L | ((long)scan << 16)));
    System.Threading.Thread.Sleep(100);
    PostMessage(h, 0x101, new IntPtr(vk), new IntPtr(0xC0000001L | ((long)scan << 16)));
  }
  public static void Close(IntPtr h) { PostMessage(h, 0x10, IntPtr.Zero, IntPtr.Zero); }
}
"@
[void][Win]::SetProcessDPIAware()
$here = (Get-Location).Path
$Disc = Join-Path $here $Disc
$out = Join-Path $here 'build\vkrun'
$play = Join-Path $here "vkrun $([char]0x141)$([char]0xF3)d$([char]0x17A) $([char]0x65E5)$([char]0x672C)"
$script:checks = 0
$script:failures = 0
$script:run = ''

function Ascii([string]$s) { $s -replace '[^\x20-\x7e]', '?' }
function Check([string]$name, [bool]$ok, [string]$more = '') {
    $script:checks++
    if (-not $ok) { $script:failures++ }
    Write-Output "vkrun: $($script:run): ${name}: $(if ($ok) { 'ok' } else { 'FAIL' })$(if ($more) { " ($more)" })"
}
# the game's output so far; it is still being written
function Read-Log([string]$path) {
    if (-not (Test-Path -LiteralPath $path)) { return @() }
    $f = [IO.File]::Open($path, 'Open', 'Read', 'ReadWrite')
    try { return @((New-Object IO.StreamReader($f, [Text.Encoding]::UTF8)).ReadToEnd() -split "`r?`n") } finally { $f.Close() }
}
function Wait-Line([string]$path, [string]$pattern, [int]$limit, [scriptblock]$meanwhile = {}) {
    $until = (Get-Date).AddSeconds($limit)
    while ((Get-Date) -lt $until) {
        if (@(Read-Log $path) -match $pattern) { return $true }
        if ($script:game.HasExited) { return $false }
        & $meanwhile
        Start-Sleep -Milliseconds 500
    }
    return $false
}
# The drawn area as the screen shows it, saved as PNG: width, height and how many colours a grid of 64 x 48 points has. A picture that is
# all of one or two colours is asked for again for 5 s (a fade), then taken as it is.
function Shoot([IntPtr]$h, [string]$name) {
    for ($try = 0; $try -lt 10; $try++) {
        $c = [Win]::Client($h)
        if ($c[2] -lt 1 -or $c[3] -lt 1) { return @{ W = $c[2]; H = $c[3]; Colours = 0 } }
        $b = New-Object Drawing.Bitmap $c[2], $c[3]
        $g = [Drawing.Graphics]::FromImage($b)
        $colours = @{}
        try {
            $g.CopyFromScreen($c[0], $c[1], 0, 0, $b.Size)
            for ($y = 0; $y -lt 48; $y++) {
                for ($x = 0; $x -lt 64; $x++) { $colours[$b.GetPixel([int][math]::Floor(($x + 0.5) * $c[2] / 64), [int][math]::Floor(($y + 0.5) * $c[3] / 48)).ToArgb()] = 1 }
            }
            $b.Save((Join-Path $out "$($script:run)-$name.png"), [Drawing.Imaging.ImageFormat]::Png)
        } finally { $g.Dispose(); $b.Dispose() }
        if ($colours.Count -gt 16) { break }
        Start-Sleep -Milliseconds 500
    }
    return @{ W = $c[2]; H = $c[3]; Colours = $colours.Count }
}
function Check-Picture([IntPtr]$h, [string]$name, [int]$w = 0, [int]$hh = 0) {
    [Win]::Top($h)
    Start-Sleep -Seconds $Seconds
    $s = Shoot $h $name
    $size = ($w -eq 0) -or ($s.W -eq $w -and $s.H -eq $hh)
    Check $name ($size -and $s.Colours -gt 16) "$($s.W)x$($s.H), $($s.Colours) colours"
}
# a picture in the window, one in full screen, and the window again
function Check-Both([IntPtr]$h, [string]$name) {
    $before = [Win]::Client($h)
    Check-Picture $h "$name-window"
    [Win]::Key($h, 0x7A, 0x57)
    $screen = [Win]::Screen()
    Check-Picture $h "$name-fullscreen" $screen[0] $screen[1]
    [Win]::Key($h, 0x7A, 0x57)
    Start-Sleep -Seconds 1
    $after = [Win]::Client($h)
    Check "$name-window-again" ($after[2] -eq $before[2] -and $after[3] -eq $before[3]) "$($after[2])x$($after[3])"
}

function Run-Game([string]$name, [bool]$vulkan) {
    $script:run = $name
    $env:MML_VK_PRESENT = if ($vulkan) { '1' } else { $null }
    $log = Join-Path $out "$name-out.txt"; $err = Join-Path $out "$name-err.txt"
    $arguments = "--play --no-launcher --window --scale 2 --no-card1 --no-card2 --no-audio --trace-state $Options --data-root `"$here`" --chd `"$Disc`" --dump-at cd:9+400 `"$(Join-Path $out "$name-title.ppm")`""
    $script:game = Start-Process -PassThru -WorkingDirectory $play -FilePath (Join-Path $play 'pc_game.exe') -ArgumentList $arguments `
        -RedirectStandardOutput $log -RedirectStandardError $err
    $null = $script:game.Handle         # without it ExitCode stays empty
    try {
        $h = [IntPtr]::Zero
        for ($i = 0; $i -lt 60 -and $h -eq [IntPtr]::Zero -and -not $script:game.HasExited; $i++) { Start-Sleep -Milliseconds 500; $h = [Win]::Of([uint32]$script:game.Id) }
        Check 'window' ($h -ne [IntPtr]::Zero)
        if ($h -eq [IntPtr]::Zero) { return }
        # the window is there before the line about it, and half a line may be there first: the space behind the renderer's name ends it
        $said = Wait-Line $err '^pc_game: video=\S+ renderer=\S+ ' 20
        $renderer = @(Read-Log $err | Where-Object { $_ -match '^pc_game: video=' })
        $want = if ($vulkan) { '^pc_game: video=windows renderer=vulkan \(' } else { '^pc_game: video=windows renderer=(?!vulkan)' }
        Check 'renderer' ($said -and $renderer.Count -ge 1 -and $renderer[0] -match $want) (Ascii "$renderer")
        [Win]::Top($h)

        # No state line tells the title: the game's own picture of it does, 400 passes after the ninth load. The opening film comes first (about 115 s).
        # The title stands 543 passes (18 s) from there, then the demo begins: vk_run.py keeps -Seconds at 5 or less.
        $title = Wait-Line $log 'dumped moment cd:9\+400 ' 240
        Check 'title reached' $title
        if (-not $title) { return }
        Check-Both $h 'title'
        [Win]::Key($h, 0x0D, 0x1C)      # Return is START
        $menu = Wait-Line $log 'stage visit .* stage=0 win=20 ' 30
        Check 'menu reached' $menu
        if (-not $menu) { [void](Shoot $h 'stuck'); return }
        Check-Both $h 'menu'
        [Win]::Key($h, 0x0D, 0x1C)      # New Game
        # the opening scenes; START goes on from each
        $script:next = (Get-Date).AddSeconds(15)
        $room = Wait-Line $log 'stage visit .* play=1 ' 300 { if ((Get-Date) -gt $script:next) { [Win]::Key($h, 0x0D, 0x1C); $script:next = (Get-Date).AddSeconds(8) } }
        $room = $room -and (Wait-Line $log 'stage visit .* area=1 play=1 ' 60)
        Check 'first room reached' $room
        if (-not $room) { [void](Shoot $h 'stuck'); return }
        Check-Both $h 'room'
        foreach ($size in @(@(1000, 480), @(480, 700), @(640, 480))) {
            [Win]::Size($h, $size[0], $size[1])
            Check-Picture $h "room-$($size[0])x$($size[1])" $size[0] $size[1]
        }
        [void][Win]::ShowWindow($h, 6)      # minimise
        Start-Sleep -Seconds $Seconds
        Check 'minimised, still running' ([Win]::IsIconic($h) -and -not $script:game.HasExited)
        [void][Win]::ShowWindow($h, 9)      # restore
        Check-Picture $h 'room-restored' 640 480
        [Win]::Close($h)
        Check 'closes' ($script:game.WaitForExit(20000))
    } finally {
        $running = -not $script:game.HasExited
        if ($running) { $script:game.Kill() }
        $script:game.WaitForExit()
        $lines = @(Read-Log $err)
        Check 'exit code 0' (-not $running -and $script:game.ExitCode -eq 0) "$($script:game.ExitCode)"
        Check 'says that the window was closed' (@(Read-Log $log) -contains 'pc_game: window closed')
        # the start line apart, Vulkan has nothing to say in a run without trouble, and nothing at all in the control
        Check 'no line about Vulkan trouble' (@($lines | Where-Object { $_ -match '^pc_game: Vulkan' }).Count -eq 0)
        $lines | Where-Object { $_ } | Select-Object -Last 12 | ForEach-Object { Write-Output "    $(Ascii $_)" }
    }
}

foreach ($folder in @($out, $play)) {
    if (Test-Path -LiteralPath $folder) { Remove-Item -LiteralPath $folder -Recurse -Force }
    New-Item -ItemType Directory -Path $folder | Out-Null
}
try {
    Copy-Item -LiteralPath (Join-Path $here 'bin\pc_game.exe') -Destination $play
    $env:HOME = $play
    $env:XDG_CONFIG_HOME = Join-Path $play 'config'
    $env:XDG_DATA_HOME = Join-Path $play 'data'
    foreach ($name in @('MML_VK_DEVICE', 'SDL_VULKAN_LIBRARY', 'SDL_VIDEO_DRIVER', 'SDL_RENDER_DRIVER')) { [Environment]::SetEnvironmentVariable($name, $null) }
    foreach ($one in @(@('control', $false), @('vulkan', $true))) {
        try { Run-Game $one[0] $one[1] } catch { Check 'the run itself' $false (Ascii "$_") }
    }
} finally {
    Compress-Archive -Path (Join-Path $out '*') -DestinationPath (Join-Path $here 'build\vkrun.zip') -Force
    Remove-Item -LiteralPath $play -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $out -Recurse -Force -ErrorAction SilentlyContinue
}
$verdict = if ($script:failures) { 'FAIL' } else { 'PASS' }
Write-Output "vkrun: $verdict ($script:checks checks, $script:failures failed)"
exit [int]($script:failures -ne 0)
