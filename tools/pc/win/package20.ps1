# The published packages on the Windows PC, as a player has them (m7-winpack20a): carries out the plan package20.py writes and hands back what
# it saw. It judges nothing: every rule is in package20.py, which tests/test_package20.py holds. Exit 0: the plan was carried out.
#   powershell -File bin\package20.ps1 -Plan plan\plan.json -Out build\package20.zip
# Everything is under one new folder, p20, removed before and after. ASCII only: the names in other letters come from the plan's JSON.
param([Parameter(Mandatory)][string]$Plan, [Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Add-Type -TypeDefinition @"
using System; using System.Text; using System.Runtime.InteropServices;
public static class Keys20 {
  delegate bool Each(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", SetLastError = true)] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static IntPtr Of(int want) { IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p != want) return true;
      var c = new StringBuilder(256); GetClassName(h, c, 256); if (c.ToString() != "SDL_app") return true; found = h; return false; }, IntPtr.Zero);
    return found; }
  public static bool Send(IntPtr h, int vk, int scan, bool down) {
    uint l = 1u | ((uint)scan << 16) | (down ? 0u : 0xC0000000u);
    return PostMessage(h, down ? 0x100u : 0x101u, (IntPtr)vk, new IntPtr(unchecked((int)l))); }
}
"@
# A person at the launcher (m7-newstart20a): the same actions as newstart20.py, with posted mouse messages and the system's own file picker.
Add-Type -TypeDefinition @"
using System; using System.Collections.Generic; using System.Text; using System.Runtime.InteropServices;
public static class New20 {
  delegate bool Each(IntPtr h, IntPtr l);
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int l, t, r, b; }
  [StructLayout(LayoutKind.Sequential)] struct Mem { public IntPtr at, all; public uint allprot, pad; public IntPtr size; public uint state, prot, type, pad2; }
  [DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, Each f, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h, int i);
  // its own style: IsWindowVisible also asks the desktop, and that of a job without a screen is never visible
  static bool Shown(IntPtr h) { return (GetWindowLong(h, -16) & 0x10000000) != 0; }
  [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out Rect r);
  [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr h);
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr h, uint m, IntPtr w, string l, uint f, uint ms, out IntPtr r);
  [DllImport("kernel32.dll")] static extern IntPtr OpenProcess(uint a, bool i, int pid);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  [DllImport("kernel32.dll")] static extern IntPtr VirtualQueryEx(IntPtr p, IntPtr at, out Mem m, IntPtr n);
  [DllImport("kernel32.dll")] static extern bool ReadProcessMemory(IntPtr p, IntPtr at, byte[] b, IntPtr n, out IntPtr got);
  public static string Class(IntPtr h) { var s = new StringBuilder(256); GetClassName(h, s, 256); return s.ToString(); }
  public static string Text(IntPtr h) { var s = new StringBuilder(512); GetWindowText(h, s, 512); return s.ToString(); }
  public static IntPtr Find(int want, string cls) { IntPtr f = IntPtr.Zero;
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p != want || Class(h) != cls || !Shown(h)) return true; f = h; return false; }, IntPtr.Zero); return f; }
  public static IntPtr Child(IntPtr top, string cls, int id) { IntPtr f = IntPtr.Zero;
    EnumChildWindows(top, (h, l) => { if (Class(h) != cls || (id >= 0 && GetDlgCtrlID(h) != id)) return true; f = h; return false; }, IntPtr.Zero); return f; }
  [DllImport("ntdll.dll")] static extern int NtSuspendProcess(IntPtr p);
  [DllImport("ntdll.dll")] static extern int NtResumeProcess(IntPtr p);
  // press and release wait in the queue together: without a real pointer over it the window is told at once that the mouse has left, and SDL then loses a later release
  public static bool Click(IntPtr h, int x, int y) { var at = new IntPtr((y << 16) | x); uint pid; GetWindowThreadProcessId(h, out pid);
    IntPtr p = OpenProcess(0x800, false, (int)pid); if (p == IntPtr.Zero || NtSuspendProcess(p) != 0) return false;
    bool ok = PostMessage(h, 0x200, IntPtr.Zero, at) && PostMessage(h, 0x201, (IntPtr)1, at) && PostMessage(h, 0x202, IntPtr.Zero, at);
    ok &= NtResumeProcess(p) == 0; CloseHandle(p); return ok; }
  public static bool Post(IntPtr h, uint m, int w) { return PostMessage(h, m, (IntPtr)w, IntPtr.Zero); }
  public static void SetText(IntPtr h, string t) { IntPtr r; SendMessageTimeout(h, 0xC, IntPtr.Zero, t, 2, 5000, out r); }
  public static string Size(IntPtr h) { Rect r; GetClientRect(h, out r); return r.r + "x" + r.b; }
  // every text in the program's own writable memory that starts with HEAD, up to its end
  public static List<string> Said(int pid, string head) { var o = new List<string>(); var want = Encoding.ASCII.GetBytes(head);
    IntPtr p = OpenProcess(0x410, false, pid); if (p == IntPtr.Zero) { o.Add("!cannot open the process"); return o; }
    long at = 0; Mem m; while (VirtualQueryEx(p, (IntPtr)at, out m, (IntPtr)Marshal.SizeOf(typeof(Mem))) != IntPtr.Zero) { long n = (long)m.size;
      if (m.state == 0x1000 && m.type == 0x20000 && (m.prot & 0xFF) == 4 && (m.prot & 0x100) == 0) for (long k = 0; k < n; k += 1 << 20) {
        var b = new byte[(int)Math.Min(n - k, (1 << 20) + 1024)]; IntPtr got; if (!ReadProcessMemory(p, (IntPtr)((long)m.at + k), b, (IntPtr)b.Length, out got)) continue;
        for (int i = Array.IndexOf(b, want[0]); i >= 0 && i + want.Length < b.Length; i = Array.IndexOf(b, want[0], i + 1)) { int j = 1; while (j < want.Length && b[i + j] == want[j]) j++;
          if (j < want.Length) continue; int e = i; while (e < b.Length && b[e] != 0 && e - i < 600) e++; string t = Encoding.UTF8.GetString(b, i, e - i); if (!o.Contains(t)) o.Add(t); } }
      at = (long)m.at + n; if (n <= 0) break; }
    CloseHandle(p); return o; }
}
"@
# A double click on a program: a console of its own, nothing redirected. This helper reads what stands in that window while it stays open, types
# Enter into it and leaves PREFIX.out and PREFIX.json. A program of its own, because it has to let go of its own console first.
$click20 = @"
using System; using System.Diagnostics; using System.IO; using System.Text; using System.Threading; using System.Runtime.InteropServices;
public static class Click20 {
  [StructLayout(LayoutKind.Sequential)] struct Info { public short w, h, x, y; public ushort attr; public short l, t, r, b, mw, mh; }
  [StructLayout(LayoutKind.Explicit)] struct Rec { [FieldOffset(0)] public ushort type; [FieldOffset(4)] public int down; [FieldOffset(8)] public ushort repeat;
    [FieldOffset(10)] public ushort vk; [FieldOffset(12)] public ushort scan; [FieldOffset(14)] public ushort ch; [FieldOffset(16)] public uint state; }
  [DllImport("kernel32.dll")] static extern bool AttachConsole(int pid);
  [DllImport("kernel32.dll")] static extern bool FreeConsole();
  [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateFileW(string n, uint a, uint s, IntPtr x, uint c, uint f, IntPtr t);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  [DllImport("kernel32.dll")] static extern bool GetConsoleScreenBufferInfo(IntPtr h, out Info i);
  [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern bool ReadConsoleOutputCharacterW(IntPtr h, [Out] char[] s, uint n, int at, out uint got);
  [DllImport("kernel32.dll")] static extern bool WriteConsoleInputW(IntPtr h, Rec[] r, uint n, out uint put);
  static IntPtr Open(string n) { return CreateFileW(n, 0xC0000000u, 3, IntPtr.Zero, 3, 0, IntPtr.Zero); }
  static string Read(int pid) {
    if (!AttachConsole(pid)) return "";
    var t = new StringBuilder(); Info s; uint n; IntPtr o = Open("CONOUT$");
    if (GetConsoleScreenBufferInfo(o, out s)) for (int y = 0; y <= s.y; y++) { var line = new char[s.w];
      if (ReadConsoleOutputCharacterW(o, line, (uint)s.w, y << 16, out n)) t.Append(line, 0, (int)n); }
    CloseHandle(o); FreeConsole(); return t.ToString(); }
  static void Enter(int pid) {
    if (!AttachConsole(pid)) return;
    uint n; var k = new Rec { type = 1, down = 1, repeat = 1, vk = 13, scan = 28, ch = 13 }; var u = k; u.down = 0;
    IntPtr i = Open("CONIN$"); WriteConsoleInputW(i, new[] { k, u }, 2, out n); CloseHandle(i); FreeConsole(); }
  public static int Main() {
    string exe = Environment.GetEnvironmentVariable("P20_EXE"), prefix = Environment.GetEnvironmentVariable("P20_OUT");
    int limit = int.Parse(Environment.GetEnvironmentVariable("P20_LIMIT"));
    var clock = Stopwatch.StartNew(); string text = "", why = ""; bool held = false;
    FreeConsole();
    var p = Process.Start(new ProcessStartInfo(exe, Environment.GetEnvironmentVariable("P20_ARGS")) {
      UseShellExecute = true, WindowStyle = ProcessWindowStyle.Hidden, WorkingDirectory = Path.GetDirectoryName(exe) });
    while (!p.WaitForExit(200) && clock.Elapsed.TotalSeconds < limit) {
      string t = Read(p.Id); if (t != "") text = t;
      if (text.Contains("Press Enter")) { held = !p.WaitForExit(3000); break; } }
    if (held) Enter(p.Id);
    if (!p.WaitForExit(10000)) { why = "limit"; p.Kill(); p.WaitForExit(); }
    File.WriteAllText(prefix + ".out", text, new UTF8Encoding(false));
    File.WriteAllText(prefix + ".json", "{\"exit\":" + p.ExitCode + ",\"why\":\"" + why + "\",\"seconds\":" + (int)clock.Elapsed.TotalSeconds +
      ",\"held\":" + (held ? "true" : "false") + ",\"sent\":0,\"refused\":0}");
    return 0; }
}
"@
$here = (Get-Location).Path
$root = Join-Path $here 'p20'
$back = Join-Path $here 'p20out'
$everyone = '*S-1-1-0'
function Clear-Work {
    foreach ($d in $root, $back) {
        if (-not [IO.Directory]::Exists($d)) { continue }
        if ($d -eq $root) { cmd /c "icacls `"$d`" /remove:d $everyone /t /c /q >nul 2>nul" }
        # rd removes a junction itself, never what it points at. A program that has just ended can hold its folder for a moment: try for a minute.
        for ($try = 0; $try -lt 60 -and [IO.Directory]::Exists($d); $try++) {
            if ($try) { Start-Sleep -Seconds 1 }
            cmd /c "rd /s /q `"$d`" 2>nul"
        }
        if ([IO.Directory]::Exists($d)) { throw "cannot remove $d" }
    }
}
function At([string]$p) { if ($p -eq '.') { $root } else { Join-Path $root $p.Replace('/', '\') } }
function Quote([string]$a) {
    if ($a.StartsWith('@')) { $a = At $a.Substring(1) }
    if ($a.Contains('"') -or $a.EndsWith('\')) { throw "an argument this script cannot quote: $a" }
    '"' + $a + '"'
}
function Sha([string]$p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLower() }
function Folder([string]$p) { [void][IO.Directory]::CreateDirectory($p) }
# The Windows user's own player folder: only a digest of its names, sizes and times is compared, before and after.
function Own-Files {
    $d = Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'mml-pc'
    if (-not [IO.Directory]::Exists($d)) { return 'none' }
    $t = (Get-ChildItem -LiteralPath $d -Recurse -Force | Sort-Object FullName | ForEach-Object { "$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)" }) -join "`n"
    [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([Text.Encoding]::UTF8.GetBytes($t)))
}
function Set-Player($r) {
    $env:HOME = At $r.home
    foreach ($v in @('XDG_CONFIG_HOME', '.config'), @('XDG_DATA_HOME', '.local/share')) {
        Set-Item "env:$($v[0])" $(if ($r.xdg) { At ($r.home + '/' + $v[1]) } else { '' })
    }
    foreach ($v in 'SDL_VIDEO_DRIVER', 'SDL_AUDIO_DRIVER') { Set-Item "env:$v" $(if ($r.window) { '' } else { 'dummy' }) }
}
# What the system itself takes a person's folders from. Only this script's own environment, and only while a program starts: Own-Files asks the same way.
$person = 'HOME', 'USERPROFILE', 'APPDATA', 'LOCALAPPDATA'
function Set-Person($r) {
    Set-Player $r
    $env:SDL_AUDIO_DRIVER = ''
    $env:HOME = ''
    $env:USERPROFILE = At $r.home
    $env:APPDATA = At ($r.home + '/AppData/Roaming')
    $env:LOCALAPPDATA = At ($r.home + '/AppData/Local')
}
function Until([int]$seconds, $s, [string]$what, $look) {
    $clock = [Diagnostics.Stopwatch]::StartNew()
    while ($true) {
        $seen = & $look
        if ($seen) { return $seen }
        if ($s.p.HasExited) { throw "stuck: ${what}: the program ended with $($s.p.ExitCode)" }
        if ($clock.Elapsed.TotalSeconds -gt $seconds) { throw "stuck: ${what}: not within $seconds s" }
        Start-Sleep -Milliseconds 100
    }
}
function Said($s, [string]$head) { @([New20]::Said($s.p.Id, $head)) }
function Person-Run($r) {
    $size = '800x660'; $verified = 'Mega Man Legends (USA) disc verified.'; $title = '^.+ 2\.\S+ \([0-9a-f]{12}(\+dirty)?\)$'
    $said = @('cannot open config ', 'cannot save config ', 'cannot write config ', 'cannot read config ', 'cannot resolve config ', 'cannot create player directory ', 'cannot use the folder of ', 'the player path is too long', 'the app''s own folder for settings and memory cards is not known', 'player paths need absolute HOME', 'the player card path is too long')
    $seconds = @{ launcher = 40; browse = 20; read = 10; start = 10; close = 40 }
    $kept = @{}
    foreach ($v in $person) { $kept[$v] = [Environment]::GetEnvironmentVariable($v) }
    try {
        Set-Person $r
        $s = Start-Run $r
    } finally { foreach ($v in $person) { [Environment]::SetEnvironmentVariable($v, $kept[$v]) } }
    $got = @{ did = @(); stuck = ''; said = @(); title = ''; chose = '' }
    $s.more = $got
    if (-not $s.p) { Finish-Runs @($s); return }
    $w = [IntPtr]::Zero
    $launcher = { $h = [New20]::Find($s.p.Id, 'SDL_app'); if ($h -ne [IntPtr]::Zero -and [New20]::Text($h) -match $title) { $h } }
    try {
        foreach ($a in $r.do) {
            $clock = [Diagnostics.Stopwatch]::StartNew()
            $limit = $seconds[$a.do]
            switch ($a.do) {
                'launcher' {
                    # the same window for a second: SDL replaces a new one when its renderer needs another kind
                    $w = Until $limit $s 'the window of the launcher' { $h = & $launcher; Start-Sleep -Seconds 1; if ($h -and $h -eq (& $launcher)) { $h } }
                    $got.title = [New20]::Text($w)
                    if ([New20]::Size($w) -ne $size) { throw "stuck: the launcher is $([New20]::Size($w)), not ${size}: its buttons lie elsewhere" }
                }
                'browse' {
                    # no pictures here: a job without a screen gets them blank. Only text lies above Browse, so clicks go down its column
                    # until the picker opens; that it opens shows what was hit.
                    $d = [IntPtr]::Zero
                    for ($y = 275; $y -lt 460 -and $d -eq [IntPtr]::Zero; $y += 12) {
                        if (-not [New20]::Click($w, 256, $y)) { throw 'stuck: the window of the launcher takes no click' }
                        $wait = [Diagnostics.Stopwatch]::StartNew()
                        while ($d -eq [IntPtr]::Zero -and $wait.ElapsedMilliseconds -lt 600) { Start-Sleep -Milliseconds 50; $d = [New20]::Find($s.p.Id, '#32770') }
                    }
                    if ($d -eq [IntPtr]::Zero) { throw 'stuck: no file picker opened' }
                    $e = Until $limit $s 'the name field of the file picker' { $h = [New20]::Child($d, 'Edit', 1148); if ($h -ne [IntPtr]::Zero) { $h } }
                    Start-Sleep -Seconds 1
                    $got.chose = At $a.file
                    [New20]::SetText($e, $got.chose)
                    [void][New20]::Post([New20]::Child($d, 'Button', 1), 0xF5, 0)
                    [void](Until $limit $s 'the file picker stays open' { [New20]::Find($s.p.Id, '#32770') -eq [IntPtr]::Zero })
                    [void](Until $limit $s 'the disc is not verified' { (Said $s $verified) -contains $verified })
                }
                'read' { $got.said += Until $limit $s "no text '$($a.head)'" { Said $s $a.head } }
                'start' {
                    [void](Until $seconds.browse $s 'the disc is not verified' { (Said $s $verified) -contains $verified })
                    [void][New20]::Click($w, 644, 632)
                    [void](Until $limit $s 'Start was pressed and the launcher stays' { -not (& $launcher) })
                    if ($s.p.HasExited -and $s.p.ExitCode) { throw "stuck: Start was pressed: the program ended with $($s.p.ExitCode)" }
                }
                'close' {
                    $w = Until $limit $s 'the window of the game' { $h = [New20]::Find($s.p.Id, 'SDL_app'); if ($h -ne [IntPtr]::Zero -and [New20]::Text($h) -notmatch $title) { $h } }
                    Start-Sleep -Seconds $a.after
                    [void][New20]::Post($w, 0x10, 0)
                }
                default { throw "no action $($a.do)" }
            }
            $got.did += , @($a.do, [math]::Round($clock.Elapsed.TotalSeconds, 1))
        }
    } catch {
        if (-not "$($_.Exception.Message)".StartsWith('stuck: ')) { if (-not $s.p.HasExited) { $s.p.Kill(); $s.p.WaitForExit() }; throw }
        $got.stuck = "$($a.do): $($_.Exception.Message.Substring(7))"
        if (-not $s.p.HasExited) {
            foreach ($h in $said) { foreach ($t in (Said $s $h)) { if ($got.said -notcontains $t) { $got.said += $t } } }
            $d = [New20]::Find($s.p.Id, '#32770')
            if ($d -ne [IntPtr]::Zero) { [void][New20]::Post($d, 0x10, 0); Start-Sleep -Seconds 1 }
            if ($w -ne [IntPtr]::Zero) { [void][New20]::Post($w, 0x10, 0) }
        }
    }
    Finish-Runs @($s)
}
function Click-Run($r) {
    Set-Player $r
    $helper = At 'click20.exe'
    if (-not [IO.File]::Exists($helper)) { Add-Type -TypeDefinition $click20 -OutputAssembly $helper -OutputType ConsoleApplication }
    $env:P20_EXE = At $r.program
    $env:P20_ARGS = ($r.args | ForEach-Object { Quote $_ }) -join ' '
    $env:P20_OUT = Join-Path $back $r.id
    $env:P20_LIMIT = "$($r.limit)"
    $p = Start-Process -PassThru -Wait -WindowStyle Hidden -FilePath $helper
    if ($p.ExitCode) { throw "the double click helper ended with $($p.ExitCode)" }
}
function Start-Run($r) {
    if (-not $r.real) { Set-Player $r }
    $exe = At $r.program
    $o = Join-Path $back "$($r.id).out"
    $e = Join-Path $back "$($r.id).err"
    $s = @{ r = $r; o = $o; window = [IntPtr]::Zero; from = 0L; rest = ''; pass = 0; sent = 0; refused = 0; clock = [Diagnostics.Stopwatch]::StartNew(); why = '' }
    try {
        $with = @{}
        if ($r.args.Count) { $with.ArgumentList = ($r.args | ForEach-Object { Quote $_ }) -join ' ' }          # Start-Process refuses an empty list
        $s.p = Start-Process -PassThru -FilePath $exe -WorkingDirectory (Split-Path $exe) @with -RedirectStandardOutput $o -RedirectStandardError $e
        $null = $s.p.Handle          # keeps the exit code readable
    } catch { $s.why = "not started: $($_.Exception.Message)" }
    $s
}
function Read-Pass($s) {
    $f = [IO.File]::Open($s.o, 'Open', 'Read', 'ReadWrite')
    try {
        [void]$f.Seek($s.from, 'Begin')
        $t = $s.rest + (New-Object IO.StreamReader($f)).ReadToEnd()
        $s.from = $f.Position
    } finally { $f.Close() }
    $cut = $t.LastIndexOf("`n") + 1
    $s.rest = $t.Substring($cut)
    $m = [regex]::Matches($t.Substring(0, $cut), '(?m)^pc_game: pass (\d+) ')
    if ($m.Count) { $s.pass = [int]$m[$m.Count - 1].Groups[1].Value }
}
function Finish-Runs($all) {
    while ($true) {
        $alive = @($all | Where-Object { $_.p -and -not $_.p.HasExited })
        if (-not $alive.Count) { break }
        foreach ($s in $alive) {
            if ($s.clock.Elapsed.TotalSeconds -gt $s.r.limit) { $s.why = 'limit'; $s.p.Kill(); $s.p.WaitForExit(); continue }
            if (-not $s.r.keys -or $s.sent -ge $s.r.keys.Count) { continue }
            Read-Pass $s
            if ($s.r.keys[$s.sent][0] -gt $s.pass) { continue }
            $s.window = [Keys20]::Of($s.p.Id)          # anew each time: the program may make its window twice
            if ($s.window -eq [IntPtr]::Zero) { continue }
            while ($s.sent -lt $s.r.keys.Count -and $s.r.keys[$s.sent][0] -le $s.pass) {
                $k = $s.r.keys[$s.sent++]
                if (-not [Keys20]::Send($s.window, $k[1], $k[2], [bool]$k[3])) { $s.refused++ }
            }
        }
        Start-Sleep -Milliseconds 20
    }
    foreach ($s in $all) {
        $code = -1
        if ($s.p) { $s.p.WaitForExit(); $code = $s.p.ExitCode }
        $row = @{ exit = $code; why = $s.why; seconds = [math]::Round($s.clock.Elapsed.TotalSeconds, 1); sent = $s.sent; refused = $s.refused }
        if ($s.more) { $row += $s.more }
        $row | ConvertTo-Json -Compress -Depth 4 | Set-Content -Encoding utf8 (Join-Path $back "$($s.r.id).json")
    }
}
function Keep-Files($step) {
    $top = At $step.from
    $dir = Join-Path $back "keep-$($step.name)"
    Folder $dir
    $rows = @()
    if ([IO.Directory]::Exists($top)) {
        foreach ($f in Get-ChildItem -LiteralPath $top -Recurse -Force -File) {
            $n = "$($rows.Count)"
            $kept = $f.Length -le 1MB
            if ($kept) { [IO.File]::Copy($f.FullName, (Join-Path $dir $n)) }
            $rows += @{ path = $f.FullName.Substring($top.Length + 1).Replace('\', '/'); size = $f.Length; sha = Sha $f.FullName; kept = $kept }
        }
    }
    ConvertTo-Json -Compress @{ files = @($rows) } -Depth 4 | Set-Content -Encoding utf8 (Join-Path $dir 'index.json')
}
function Do-Step($step) {
    switch ($step.op) {
        'unpack' { Expand-Archive -LiteralPath (Join-Path $here "zip\$($step.zip)") -DestinationPath (At $step.to) }
        'folder' { Folder (At $step.to) }
        'write' { $p = At $step.to; Folder (Split-Path $p)          # a settings file names the disc from the work folder: disc=@name
                  $t = [regex]::Replace($step.text, '(?m)^disc=@(.*)$', { param($m) 'disc=' + (At $m.Groups[1].Value) })
                  [IO.File]::WriteAllText($p, $t, (New-Object Text.UTF8Encoding $false)) }
        'copy' { $p = At $step.to; Folder (Split-Path $p); [IO.File]::Copy((At $step.from), $p, $true) }
        'move' { [IO.Directory]::Move((At $step.from), (At $step.to)) }
        'disc' { $p = At $step.to; Folder (Split-Path $p); [void](New-Item -ItemType HardLink -Path $p -Value (Join-Path $here "disks\$($step.file)")) }
        'junction' { $p = At $step.to; Folder (Split-Path $p); Folder (At $step.from); [void](New-Item -ItemType Junction -Path $p -Value (At $step.from)) }
        'deny' { cmd /c "icacls `"$(At $step.to)`" /deny $everyone`:(OI)(CI)(WD,AD,WEA,WA,DC) /q >nul"; if ($LASTEXITCODE) { throw 'icacls failed' }
                 $t = Join-Path (At $step.to) 'deny-probe'; $wrote = $true; try { [IO.File]::WriteAllText($t, 'x') } catch { $wrote = $false }
                 if ($wrote) { throw 'the folder is still writable' } }
        'allow' { cmd /c "icacls `"$(At $step.to)`" /remove:d $everyone /q >nul"; if ($LASTEXITCODE) { throw 'icacls failed' } }
        'flip' { $p = At $step.to; $b = [IO.File]::ReadAllBytes($p); $b[$step.at] = $b[$step.at] -bxor 0xFF; [IO.File]::WriteAllBytes($p, $b) }
        'keep' { Keep-Files $step }
        'person' { Person-Run $step.runs[0] }
        'click' { Click-Run $step.runs[0] }
        'run' { $started = @($step.runs | ForEach-Object { Start-Run $_ }); Finish-Runs $started }
        default { throw "unknown step $($step.op)" }
    }
}
Clear-Work
Folder $root
Folder $back
$before = Own-Files
$plan20 = [IO.File]::ReadAllText((Join-Path $here $Plan)) | ConvertFrom-Json
$notes = @()
$at = 0
try {
    foreach ($step in $plan20.steps) {
        try { Do-Step $step } catch { $notes += "step $at $($step.op): $($_.Exception.Message)"; Write-Output $notes[-1]; if (-not $step.may_fail) { break } }
        $at++
    }
    @{ side = 'windows'; root = $root; steps = $at; notes = @($notes); own_before = $before; own_after = (Own-Files); os = "$([Environment]::OSVersion.Version)";
       powershell = "$($PSVersionTable.PSVersion)"; plan = (Sha (Join-Path $here $Plan)) } | ConvertTo-Json -Compress | Set-Content -Encoding utf8 (Join-Path $back 'side.json')
    $zip = Join-Path $here $Out
    if ([IO.File]::Exists($zip)) { [IO.File]::Delete($zip) }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($back, $zip)
    Write-Output "package20: $at of $($plan20.steps.Count) steps carried out"
} finally { Clear-Work }
exit 0
