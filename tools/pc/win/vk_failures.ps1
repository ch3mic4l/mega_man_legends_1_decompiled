# The Vulkan start's failure paths on Windows, without a screen (tools/pc/win/vk_run.py --failures; m7-winvk20a). Each line of tests/vk_failures.txt
# is one start of pc_vkpresenttest.exe on SDL's offscreen driver with the stand-in loader's DLL beside it, in a plain folder and in one with
# letters outside every western code page. ASCII source: such letters are written as [char]0x.. . The current folder is the task folder;
# everything is written under its vkfail\ folder, made anew and removed at the end. A start that hangs (a message box nobody answers)
# is ended after 60 s and fails. Prints one "vkfail: NAME: ok|FAIL" line per start and a last PASS/FAIL line.
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
$root = Join-Path $here 'vkfail'
$program = Join-Path $here 'bin\pc_vkpresenttest.exe'
$fakes = Join-Path $here 'vk'
$script:checks = 0
$script:failures = 0

function Ascii([string]$s) { $s -replace '[^\x20-\x7e]', '?' }

# One start in $dir: the exit code (-1: ended after 60 s) and the two outputs' lines
function Start-Case([string]$dir, [string]$argument) {
    $out = Join-Path $root 'out.txt'; $err = Join-Path $root 'err.txt'
    $p = Start-Process -PassThru -WindowStyle Hidden -WorkingDirectory $dir -FilePath (Join-Path $dir 'pc_vkpresenttest.exe') `
        -ArgumentList $argument -RedirectStandardOutput $out -RedirectStandardError $err
    $null = $p.Handle                   # without it ExitCode stays empty
    $code = -1
    if ($p.WaitForExit(60000)) { $p.WaitForExit(); $code = $p.ExitCode } else { $p.Kill(); $p.WaitForExit() }
    $utf8 = New-Object Text.UTF8Encoding($false)
    return @{ Code = $code; Out = [IO.File]::ReadAllLines($out, $utf8); Err = [IO.File]::ReadAllLines($err, $utf8) }
}

if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
New-Item -ItemType Directory -Path $root | Out-Null
$env:SDL_VIDEO_DRIVER = 'offscreen'
$env:SDL_AUDIO_DRIVER = 'dummy'
$env:SDL_RENDER_DRIVER = 'software'
# Off the "windows" video driver SDL's software renderer first tries a GPU renderer of its own behind the window, on Windows SDL's Vulkan
# one too: that would run on the stand-in, which answers our presenter's calls only. The game's own window never takes that way.
$env:SDL_FRAMEBUFFER_ACCELERATION = '0'
$env:MML_VK_PRESENT = '1'
$env:MML_VK_DEVICE = $null
$rows = @([IO.File]::ReadAllLines((Join-Path $fakes 'vk_failures.txt')) | Where-Object { $_ -and -not $_.StartsWith('#') })
$folders = @(@('plain', 'plain'), @('letters', "$([char]0x141)$([char]0xF3)d$([char]0x17A) $([char]0x65E5)$([char]0x672C)"))
foreach ($folder in $folders) {
    $dir = Join-Path $root $folder[1]
    New-Item -ItemType Directory -Path $dir | Out-Null
    Copy-Item -LiteralPath $program -Destination $dir
    Copy-Item -LiteralPath (Join-Path $fakes 'fakevk.dll') -Destination (Join-Path $dir 'stand-in.dll')
    $beside = Join-Path $dir 'vulkan-1.dll'         # the program's own folder is searched before the system's
    foreach ($row in $rows) {
        $loader, $mode, $case, $outcome, $reason = $row.Split('|') | ForEach-Object { $_.Trim() }
        $env:SDL_VULKAN_LIBRARY = $null
        $env:MML_FAKE_VK = $mode
        switch ($loader) {
            'ok' { Copy-Item -LiteralPath (Join-Path $fakes 'fakevk.dll') -Destination $beside -Force }
            'no-entry' { Copy-Item -LiteralPath (Join-Path $fakes 'fakevk_noentry.dll') -Destination $beside -Force }
            'broken' { [IO.File]::WriteAllText($beside, 'no library') }
            'ours-broken' { [IO.File]::WriteAllText($beside, 'no library'); $env:SDL_VULKAN_LIBRARY = Join-Path $dir 'stand-in.dll' }
            'missing' { Remove-Item -LiteralPath $beside -Force -ErrorAction SilentlyContinue; $env:SDL_VULKAN_LIBRARY = Join-Path $dir 'not-there\vulkan-1.dll' }
            default { throw "unknown loader $loader" }
        }
        $r = Start-Case $dir $case
        $lines = @($r.Err | Where-Object { $_.StartsWith('pc_game: Vulkan') })
        $stand = @($r.Err | Where-Object { $_.Contains('renderer=vulkan (stand-in)') }).Count -eq 1
        $software = @($r.Err | Where-Object { $_.Contains('renderer=software') }).Count -eq 1
        $end = '; using the standard renderer'
        $ok = switch ($outcome) {
            'start' { $lines.Count -eq 1 -and $lines[0].StartsWith('pc_game: Vulkan cannot start: ') -and $lines[0].EndsWith($end) -and $lines[0].Contains($reason) -and $software -and -not $stand }
            'stop' { $lines.Count -eq 2 -and $lines[0].EndsWith('; started again on stand-in') -and $lines[1].StartsWith('pc_game: Vulkan stopped: ') -and $lines[1].EndsWith($end) -and $lines[1].Contains($reason) -and $stand }
            'run' { $lines.Count -eq 0 -and $stand }
            default { throw "unknown outcome $outcome" }
        }
        $ok = $ok -and $r.Code -eq 0 -and $r.Out -contains 'vkpresent: PASS'
        $script:checks++
        if (-not $ok) { $script:failures++ }
        Write-Output "vkfail: $($folder[0]): $loader ${mode}: $(if ($ok) { 'ok' } else { "FAIL (exit $($r.Code))" })"
        if ($ok) { $lines | ForEach-Object { Write-Output "    $(Ascii $_)" } }
        else { @($r.Out) + @($r.Err) | Select-Object -Last 10 | ForEach-Object { Write-Output "    $(Ascii $_)" } }
    }
}
Remove-Item -LiteralPath $root -Recurse -Force
if ($script:checks -ne 2 * $rows.Count -or $rows.Count -eq 0) { $script:failures++ }
$verdict = if ($script:failures) { 'FAIL' } else { 'PASS' }
Write-Output "vkfail: $verdict ($script:checks starts, $script:failures failed)"
exit [int]($script:failures -ne 0)
