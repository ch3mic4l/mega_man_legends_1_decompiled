# The 2.0 player start on Windows (tools/pc/win/player20_run.py): the settings and memory cards beside synthetic 1.0 ones (and, with -Old10, beside
# the real 1.0.1 program), and paths with a space and
# letters outside ASCII. ASCII source: such letters are written as [char]0x.. . The current folder is the task folder; everything is written
# under its player20\ folder, which is made anew and removed at the end. XDG_CONFIG_HOME, XDG_DATA_HOME and HOME always point there, so the
# user's own settings and saves are never opened. Prints one "player20: NAME: ok|FAIL" line per check and a last PASS/FAIL line.
param([string]$Exe = 'bin\pc_game.exe', [string]$Disc = 'disks\MEGAMAN_LEGENDS.chd', [string]$Card = 'cards\legacy.mcd',
      [string]$Other = 'cards\other.mcd', [string]$Old10 = '')
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
$Exe = Join-Path $here $Exe
$Disc = Join-Path $here $Disc
$Card = Join-Path $here $Card
$Other = Join-Path $here $Other
if ($Old10) { $Old10 = Join-Path $here $Old10 }
$root = Join-Path $here 'player20'
$script:checks = 0
$script:failures = 0
$script:log = @()
$utf8 = New-Object System.Text.UTF8Encoding($false)

function Ascii([string]$s) { $s -replace '[^\x20-\x7e]', '?' }
function Check([string]$name, [bool]$ok) {
    $script:checks++
    if ($ok) { Write-Output "player20: ${name}: ok"; return }
    $script:failures++
    Write-Output "player20: ${name}: FAIL"
    $script:log | Select-Object -Last 8 | ForEach-Object { Write-Output "    $(Ascii $_)" }
}
function Hash([string]$path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
function Exists([string]$path) { Test-Path -LiteralPath $path }

# One start: a fresh HOME per case; returns the exit code, the output is in $script:log.
function Play([string]$dir, [string[]]$more, [bool]$chd = $true, [string]$program = $Exe) {
    $env:HOME = $dir
    $env:XDG_CONFIG_HOME = Join-Path $dir 'config'
    $env:XDG_DATA_HOME = Join-Path $dir 'data'
    $arguments = @('--play', '--headless', '--no-audio', '--frames', '30')
    if ($chd) { $arguments += @('--chd', $Disc) }
    $arguments += $more
    $ErrorActionPreference = 'Continue'
    $global:LASTEXITCODE = -1        # a program that cannot be started leaves it as it is: never the previous start's 0
    $script:log = @(& $program @arguments 2>&1 | ForEach-Object { "$_" })
    return $LASTEXITCODE
}
function Case([string]$name) {
    $dir = Join-Path $root $name
    New-Item -ItemType Directory -Force -Path (Join-Path $dir 'data\mml-pc') | Out-Null
    return $dir
}
function Settings([string]$dir, [string[]]$lines, [string]$name = 'config-2.0.ini') {
    $folder = Join-Path $dir 'config\mml-pc'
    New-Item -ItemType Directory -Force -Path $folder | Out-Null
    [IO.File]::WriteAllText((Join-Path $folder $name), ($lines -join "`n") + "`n", $utf8)
}

# 2.0's settings file in $dir is a byte copy of the 1.0 one, and no temporary file is left
function Copied([string]$dir) {
    $folder = Join-Path $dir 'config\mml-pc'
    $a = Join-Path $folder 'config.ini'; $b = Join-Path $folder 'config-2.0.ini'
    return (Exists $a) -and (Exists $b) -and (Hash $a) -eq (Hash $b) -and @(Get-ChildItem -LiteralPath $folder).Count -eq 2
}

# $new is the import of $old: every byte the same but the imported save's 2.0 record (block 1, bytes 0x1F00-0x1FFF), which is marked
# imported with the play time of the synthetic counter (2700 passes = 90000 ms).
function Imported([string]$old, [string]$new) {
    if (-not (Exists $new)) { return $false }
    $a = [IO.File]::ReadAllBytes($old)
    $b = [IO.File]::ReadAllBytes($new)
    if ($a.Length -ne 131072 -or $b.Length -ne 131072) { return $false }
    $at = 0x2000 + 0x1F00
    if ([Text.Encoding]::ASCII.GetString($b, $at, 4) -ne 'MMLX') { return $false }
    if ([BitConverter]::ToUInt32($b, $at + 8) -ne 1 -or [BitConverter]::ToUInt64($b, $at + 12) -ne 90000) { return $false }
    [Array]::Clear($a, $at, 0x100)
    [Array]::Clear($b, $at, 0x100)
    return [Convert]::ToBase64String($a) -ceq [Convert]::ToBase64String($b)
}

if (Exists $root) { Get-ChildItem -LiteralPath $root -Recurse -File | ForEach-Object { $_.IsReadOnly = $false }; Remove-Item -LiteralPath $root -Recurse -Force }
New-Item -ItemType Directory -Path $root | Out-Null
$legacyHash = Hash $Card

# 1. the default card with a 1.0 card there: imported once, the 1.0 file untouched
$d = Case 'first'; $old = Join-Path $d 'data\mml-pc\card1.mcd'; $new = Join-Path $d 'data\mml-pc\card1-2.0.mcd'
Copy-Item -LiteralPath $Card -Destination $old
$ini = Join-Path $d 'config\mml-pc\config.ini'; $ini20 = Join-Path $d 'config\mml-pc\config-2.0.ini'
Settings $d @('[audio]', 'volume=60') 'config.ini'
$iniHash = Hash $ini
$rc = Play $d @()
Check 'first start: exit 0' ($rc -eq 0)
Check 'first start: says what the build is' (@($script:log -match '^Mega Man Legends 2\.0 test build 2\.').Count -eq 1)
Check 'first start: the 1.0 settings are copied, and unchanged' ((Copied $d) -and (Hash $ini) -eq $iniHash)
Settings $d @('[audio]', 'volume=70') 'config.ini'
Check 'first start: the 2.0 card holds the 1.0 save, marked imported' (Imported $old $new)
Check 'first start: the 1.0 card is unchanged' ((Hash $old) -eq $legacyHash)
$first = if (Exists $new) { Hash $new } else { '' }
Copy-Item -LiteralPath $Other -Destination $old -Force
$otherHash = Hash $old
$rc = Play $d @()
Check 'second start: exit 0' ($rc -eq 0)
Check 'second start: the settings are not copied again' ((Exists $ini20) -and (Hash $ini20) -eq $iniHash)
Check 'second start: no second import (the 1.0 card changed meanwhile)' ($first -ne '' -and (Hash $new) -eq $first)
Check 'second start: the 1.0 card is unchanged' ((Hash $old) -eq $otherHash)
Remove-Item -LiteralPath $old
$rc = Play $d @()
Check 'third start, the 1.0 card gone: exit 0, the 2.0 card kept' ($rc -eq 0 -and $first -ne '' -and (Hash $new) -eq $first -and -not (Exists $old))

# 2. a read-only 1.0 card
$d = Case 'readonly'; $old = Join-Path $d 'data\mml-pc\card1.mcd'; $new = Join-Path $d 'data\mml-pc\card1-2.0.mcd'
Copy-Item -LiteralPath $Card -Destination $old
(Get-Item -LiteralPath $old).IsReadOnly = $true
$rc = Play $d @()
Check 'read-only 1.0 card: exit 0, imported' ($rc -eq 0 -and (Imported $old $new))
Check 'read-only 1.0 card: unchanged and still read-only' ((Hash $old) -eq $legacyHash -and (Get-Item -LiteralPath $old).IsReadOnly)
Check 'read-only 1.0 card: the 2.0 card is writable' ((Exists $new) -and -not (Get-Item -LiteralPath $new).IsReadOnly)

# 3. no 1.0 card: a blank 2.0 card, no 1.0 file made
$d = Case 'missing'; $old = Join-Path $d 'data\mml-pc\card1.mcd'; $new = Join-Path $d 'data\mml-pc\card1-2.0.mcd'
$rc = Play $d @()
$blank = (Exists $new) -and ([IO.File]::ReadAllBytes($new)).Length -eq 131072 -and ([IO.File]::ReadAllBytes($new))[0x80] -eq 0xA0
Check 'no 1.0 card: exit 0, a blank 2.0 card' ($rc -eq 0 -and $blank)
Check 'no 1.0 card: none is made' (-not (Exists $old))
Check 'no 1.0 settings: 2.0 makes its own file only' ((Exists (Join-Path $d 'config\mml-pc\config-2.0.ini')) -and -not (Exists (Join-Path $d 'config\mml-pc\config.ini')))

# 4. a 1.0 card in use, and one of a wrong size: refused, no 2.0 card is made
$d = Case 'busy'; $old = Join-Path $d 'data\mml-pc\card1.mcd'; $new = Join-Path $d 'data\mml-pc\card1-2.0.mcd'
Copy-Item -LiteralPath $Card -Destination $old
$lock = [IO.File]::Open("$old.lock", 'Create', 'ReadWrite', 'ReadWrite')
$lock.Lock(0, 1)
$rc = Play $d @()
$lock.Close()
Check 'a 1.0 card in use: refused, nothing made' ($rc -ne 0 -and -not (Exists $new) -and (Hash $old) -eq $legacyHash)
[IO.File]::WriteAllBytes($old, (New-Object byte[] 100))
Remove-Item -LiteralPath "$old.lock"
$rc = Play $d @()
Check 'a 1.0 card of a wrong size: refused, nothing made' ($rc -ne 0 -and -not (Exists $new) -and (Get-Item -LiteralPath $old).Length -eq 100)

# 5. a space and letters outside ASCII: e acute (in the western code page), and l stroke with two kanji (in no western code page)
$words = @(@('western', "Jos$([char]0xE9) saves"), @('unicode', "$([char]0x141)$([char]0xF3)d$([char]0x17A) $([char]0x65E5)$([char]0x672C)"))
foreach ($word in $words) {
    $tag = $word[0]; $name = $word[1]
    $d = Case $name; $old = Join-Path $d 'data\mml-pc\card1.mcd'; $new = Join-Path $d 'data\mml-pc\card1-2.0.mcd'
    Copy-Item -LiteralPath $Card -Destination $old
    Settings $d @('[audio]', 'volume=60') 'config.ini'
    $rc = Play $d @()
    Check "${tag}: config and card folders: exit 0" ($rc -eq 0)
    Check "${tag}: the 1.0 settings are copied in that folder" (Copied $d)
    Check "${tag}: the default card is imported there" ((Imported $old $new) -and (Hash $old) -eq $legacyHash)

    $mine = Join-Path $d "$name my card.mcd"; $mine20 = Join-Path $d "$name my card-2.0.mcd"
    Copy-Item -LiteralPath $Card -Destination $mine
    $rc = Play $d @('--card1', $mine)
    Check "${tag}: --card1 PATH is imported beside it" ($rc -eq 0 -and (Imported $mine $mine20) -and (Hash $mine) -eq $legacyHash)

    $two = Join-Path $d "$name second.mcd"; $two20 = Join-Path $d "$name second-2.0.mcd"
    if (Exists $mine20) { Remove-Item -LiteralPath $mine20 }
    Copy-Item -LiteralPath $Card -Destination $two
    Settings $d @('[cards]', "card1=$mine", 'card2=1', "card2_path=$two")
    $rc = Play $d @()
    Check "${tag}: card1 and card2_path of a UTF-8 config-2.0.ini are imported" ($rc -eq 0 -and (Imported $mine $mine20) -and (Imported $two $two20))

    $image = Join-Path $d "$name disc.chd"
    New-Item -ItemType HardLink -Path $image -Value $Disc | Out-Null
    Settings $d @('[game]', "disc=$image")
    $rc = Play $d @() $false
    Check "${tag}: disc of a UTF-8 config-2.0.ini" ($rc -eq 0)
}

# 6. the real 1.0.1 program and this one in one home, in turn: each leaves the other's files as they were
if ($Old10) {      # not $Old: PowerShell's names have no case, and $old is a card path above
    $d = Case 'beside'; $data = Join-Path $d 'data\mml-pc'; $folder = Join-Path $d 'config\mml-pc'
    $mine = @((Join-Path $folder 'config.ini'), (Join-Path $data 'card1.mcd'))
    $theirs = @((Join-Path $folder 'config-2.0.ini'), (Join-Path $data 'card1-2.0.mcd'))
    function Same([string[]]$files, [string[]]$hashes) {
        for ($i = 0; $i -lt $files.Count; $i++) { if (-not (Exists $files[$i]) -or (Hash $files[$i]) -ne $hashes[$i]) { return $false } }
        return $true
    }
    Copy-Item -LiteralPath $Card -Destination $mine[1]
    Settings $d @('[audio]', 'volume=60') 'config.ini'
    $rc = Play $d @() $true $Old10
    Check 'beside 1.0.1: 1.0.1 starts' ($rc -eq 0 -and -not (Exists $theirs[0]) -and -not (Exists $theirs[1]))
    $before = @($mine | ForEach-Object { Hash $_ })
    $rc = Play $d @()
    Check 'beside 1.0.1: 2.0 starts and changes none of its files' ($rc -eq 0 -and (Copied $d) -and (Same $mine $before))
    Settings $d @('[audio]', 'volume=60', '[options]', 'game.fast_loading=on', '[mouse]', 'square=left')
    $rc = Play $d @()
    $after = @($theirs | ForEach-Object { Hash $_ })
    $rc2 = Play $d @() $true $Old10
    $quiet = -not ($script:log -match 'invalid section')
    Check 'beside 1.0.1: 1.0.1 starts again, no warning about 2.0 settings' ($rc -eq 0 -and $rc2 -eq 0 -and $quiet)
    Check 'beside 1.0.1: both sets of files are unchanged' ((Same $mine $before) -and (Same $theirs $after))
}

Get-ChildItem -LiteralPath $root -Recurse -File | ForEach-Object { if ($_.IsReadOnly) { $_.IsReadOnly = $false } }
Remove-Item -LiteralPath $root -Recurse -Force
$verdict = if ($script:failures) { 'FAIL' } else { 'PASS' }
Write-Output "player20: $verdict ($script:checks checks, $script:failures failed)"
exit [int]($script:failures -ne 0)
