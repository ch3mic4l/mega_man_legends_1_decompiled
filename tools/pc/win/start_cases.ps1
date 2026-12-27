# What a player gets at the start on Windows (m7-inimsg20a): carries out the plan tools/pc/start_cases.py writes and hands back what it saw.
# It judges nothing: every rule is in start_cases.py. Exit 0: the plan was carried out (a step that failed is in the case's "errors").
#   powershell -File bin\start_cases.ps1 -Plan plan\plan.json -Out build\start_cases.json
# Everything is under one new folder, sc20, removed before and after; the Windows user's own player folder is only compared (a digest of
# names, sizes and times) before and after. ASCII only: names in other letters come from the plan's JSON.
param([Parameter(Mandatory)][string]$Plan, [Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$here = (Get-Location).Path
$top = Join-Path $here 'sc20'
$everyone = '*S-1-1-0'
$drives = @()
function Clear-Work {
    foreach ($l in $script:drives) { cmd /c "subst $l`: /d >nul 2>nul" }
    $script:drives = @()
    if (-not [IO.Directory]::Exists($top)) { return }
    cmd /c "icacls `"$top`" /remove:d $everyone /t /c /q >nul 2>nul"
    cmd /c "attrib -R `"$top\*`" /S /D >nul 2>nul"
    for ($try = 0; $try -lt 60 -and [IO.Directory]::Exists($top); $try++) {
        if ($try) { Start-Sleep -Seconds 1 }
        cmd /c "rd /s /q `"$top`" 2>nul"
    }
    if ([IO.Directory]::Exists($top)) { throw "cannot remove $top" }
}
function Folder([string]$p) { [void][IO.Directory]::CreateDirectory($p) }
function At([string]$p) { Join-Path $script:root $p.Replace('/', '\') }
function Expand([string]$t) {
    $unc = '\\localhost\' + $script:root.Substring(0, 1) + '$' + $script:root.Substring(2) + '\'
    $t.Replace('@unc/', $unc).Replace('@/', $script:root + '\')
}
function Quote([string]$a) {
    $a = Expand $a
    if ($a.Contains('"') -or $a.EndsWith('\')) { throw "an argument this script cannot quote: $a" }
    '"' + $a + '"'
}
function Own-Files {
    $d = Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'mml-pc'
    if (-not [IO.Directory]::Exists($d)) { return 'none' }
    $t = (Get-ChildItem -LiteralPath $d -Recurse -Force | Sort-Object FullName | ForEach-Object { "$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)" }) -join "`n"
    [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash([Text.Encoding]::UTF8.GetBytes($t)))
}
function Deny([string]$p, [string]$rights, [bool]$tree) {
    $flags = if ($tree) { '(OI)(CI)' } else { '' }
    cmd /c "icacls `"$p`" /deny $everyone`:$flags$rights /q >nul"
    if ($LASTEXITCODE) { throw 'icacls failed' }
}
function Keep-Files {
    $rows = @{}
    foreach ($f in Get-ChildItem -LiteralPath $script:root -Recurse -Force -ErrorAction SilentlyContinue) {
        $rel = $f.FullName.Substring($script:root.Length + 1).Replace('\', '/')
        if ($f.PSIsContainer) { $rows[$rel] = @{ kind = 'folder' }; continue }
        if ($rel.EndsWith('.chd') -or $rel.EndsWith('.exe')) { $rows[$rel] = @{ kind = 'link' }; continue }
        try {
            $b = [IO.File]::ReadAllBytes($f.FullName)
            $row = @{ kind = 'file'; size = $b.Length; sha = ([BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($b)) -replace '-', '').ToLower() }
            if ($b.Length -le 8192) { $row.b64 = [Convert]::ToBase64String($b) }
            $rows[$rel] = $row
        } catch { $rows[$rel] = @{ kind = 'file'; unread = $_.Exception.GetType().Name } }
    }
    $rows
}
function Start-Run($r) {
    $env:HOME = At 'home'; $env:XDG_CONFIG_HOME = At 'cfg'; $env:XDG_DATA_HOME = At 'data'
    $env:SDL_VIDEO_DRIVER = $r.video; $env:SDL_AUDIO_DRIVER = 'dummy'
    foreach ($e in $r.env.PSObject.Properties) { Set-Item "env:$($e.Name)" (Expand $e.Value) }
    $exe = if ($r.program -eq 'game') { Join-Path $here 'bin\pc_game.exe' } else { (At $r.program) + '.exe' }
    $cwd = At $(if ($r.cwd) { $r.cwd } else { 'cwd' })
    $n = $script:files++
    $s = @{ r = $r; o = (Join-Path $top "out$n.txt"); e = (Join-Path $top "err$n.txt"); clock = [Diagnostics.Stopwatch]::StartNew(); why = '' }
    try {
        $s.p = Start-Process -PassThru -FilePath $exe -WorkingDirectory $cwd -ArgumentList (($r.args | ForEach-Object { Quote $_ }) -join ' ') `
            -RedirectStandardOutput $s.o -RedirectStandardError $s.e
        $null = $s.p.Handle
    } catch { $s.why = "not started: $($_.Exception.Message)" }
    $s
}
function Finish-Runs($all, $entry) {
    foreach ($s in $all) {
        $code = -1
        if ($s.p) {
            $left = [int][math]::Max(1, ($s.r.limit - $s.clock.Elapsed.TotalSeconds) * 1000)
            if (-not $s.p.WaitForExit($left)) { $s.why = 'limit'; $s.p.Kill() }
            $s.p.WaitForExit(); $code = $s.p.ExitCode
        }
        $o = if ([IO.File]::Exists($s.o)) { [IO.File]::ReadAllText($s.o, [Text.Encoding]::UTF8) } else { '' }
        $e = if ([IO.File]::Exists($s.e)) { [IO.File]::ReadAllText($s.e, [Text.Encoding]::UTF8) } else { '' }
        $entry.runs[$s.r.id] = @{ exit = $code; why = $s.why; seconds = [math]::Round($s.clock.Elapsed.TotalSeconds, 1); out = $o; err = $e }
    }
}
function Do-Step($step, $entry) {
    switch ($step.op) {
        'write' { $p = At $step.to; Folder (Split-Path $p)
                  if ($null -ne $step.b64) { [IO.File]::WriteAllBytes($p, [Convert]::FromBase64String($step.b64)) }
                  else { $enc = switch ($step.encoding) { 'utf-8' { New-Object Text.UTF8Encoding $false } 'utf-8-sig' { New-Object Text.UTF8Encoding $true }
                                                          'utf-16' { New-Object Text.UnicodeEncoding $false, $true } default { throw "encoding $($step.encoding)" } }
                         [IO.File]::WriteAllText($p, (Expand $step.text), $enc) } }
        'folder' { Folder (At $step.to) }
        'disc' { $p = At $step.to; Folder (Split-Path $p); [void](New-Item -ItemType HardLink -Path $p -Value $script:disc) }
        'program' { $p = (At $step.to) + '.exe'; Folder (Split-Path $p); [IO.File]::Copy((Join-Path $here 'bin\pc_game.exe'), $p) }
        'drive' { $l = $step.letter; if ([IO.Directory]::Exists("$l`:\")) { throw "drive $l is in use" }
                  cmd /c "subst $l`: `"$(At $step.to)`" >nul"; if ($LASTEXITCODE) { throw 'subst failed' }; $script:drives += $l }
        'mode' { $p = At $step.to
                 switch ($step.what) {
                     'readonly' { [IO.File]::SetAttributes($p, 'ReadOnly') }
                     'noread' { Deny $p '(RD)' $false
                                $read = $true; try { [void][IO.File]::ReadAllBytes($p) } catch { $read = $false }; if ($read) { throw 'the file is still readable' } }
                     'nowrite' { Deny $p '(WD,AD,WEA,WA,DC)' $true
                                 $wrote = $true; try { [IO.File]::WriteAllText((Join-Path $p 'probe'), 'x') } catch { $wrote = $false }; if ($wrote) { throw 'the folder is still writable' } }
                     'closed' { Deny $p '(F)' $true
                                # the entry leaves the list of names readable; what it must refuse is reading a file there and making one
                                $open = ''; try { [IO.File]::WriteAllText((Join-Path $p 'probe'), 'x'); $open = 'a file can be made' } catch { }
                                foreach ($f in [IO.Directory]::GetFiles($p)) { try { [void][IO.File]::ReadAllBytes($f); $open = "$f can be read" } catch { } }
                                if ($open) { throw "the folder is still open: $open" } }
                     default { throw "mode $($step.what)" } } }
        'run' { $started = @($step.runs | ForEach-Object { Start-Run $_ }); Finish-Runs $started $entry }
        'keep' { $entry.kept[$step.name] = Keep-Files }
        default { throw "unknown step $($step.op)" }
    }
}
Clear-Work
Folder $top
$before = Own-Files
$plan20 = [IO.File]::ReadAllText((Join-Path $here $Plan)) | ConvertFrom-Json
$script:disc = (Get-ChildItem -LiteralPath (Join-Path $here 'disks') -File | Select-Object -First 1).FullName
$script:files = 0
$cases = @{}
$entry = $null
$failed = 0
try {
    foreach ($step in $plan20.steps) {
        if ($step.op -eq 'case') {
            $script:root = Join-Path $top $step.name
            Folder (At 'cwd')
            $entry = @{ root = $script:root; runs = @{}; kept = @{}; errors = @() }
            $cases[$step.name] = $entry
            continue
        }
        try { Do-Step $step $entry } catch { $entry.errors += "$($step.op) $($step.to): $($_.Exception.Message)"; Write-Output "$($step.case): $($entry.errors[-1])" }
    }
} catch { Write-Output "plan: $($_.Exception.Message)"; $failed = 1 }
$own = if ((Own-Files) -eq $before) { 'same' } else { 'CHANGED' }
@{ system = 'windows'; cases = $cases; own = $own; powershell = "$($PSVersionTable.PSVersion)" } | ConvertTo-Json -Depth 8 -Compress |
    Set-Content -Encoding utf8 (Join-Path $here $Out)
Clear-Work
Write-Output "start_cases.ps1: $($cases.Count) case runs, the user's own player folder: $own"
exit $failed
