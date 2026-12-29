# Mega Man Legends PC 1.0 release notes

- Release revision: `65e4041ccf9e67f7a5172598ca3e1e6cb7bd7a77` (tags `v1.0-linux` and `v1.0-windows`, both on this commit)
- Release date: 2026-12-05

1.0 is a native PC port of the US PlayStation release of Mega Man Legends (NTSC-U, SLUS-00603) for Linux and Windows on x86-64. It keeps the original gameplay and menus. It comes as two GitHub releases on the project's private repository, **1.0 Linux** (tag `v1.0-linux`) and **1.0 Windows** (tag `v1.0-windows`), each with a ready-built program, and as the tagged source checkout to build yourself. No download contains game data: you need your own disc image of the US release (CHD or raw BIN/CUE). [Release procedure](release-audit-1.0.md#release-procedure) · [Build guide](building-from-your-disc.md)

The project’s own work is [MIT-licensed](../LICENSE). Each binary archive carries `THIRD_PARTY_NOTICES.txt`, the licences of the libraries linked into the program, and the [release audit](release-audit-1.0.md) lists the third-party terms.

## Shared notes (both releases)

- The desktop launcher opens on first start. Choose your CHD or CUE image (Start becomes available when it is recognised as the US release) and save your settings.
- Configure keyboard and gamepad controls, display and sound. The port saves settings and supports two persistent memory-card slots.
- Original CD timing is the default, including loading waits. [Player guide](playing.md) · [Release plan](PLAN.md#part-3-incremental-execution)
- Each archive has `README-FIRST.txt` with the first-run steps; the [player guide](playing.md) has the full controls and options.

## 1.0 Linux

- Download `mml-pc-1.0-linux-x86_64.tar.gz` (and its `.sha256`), unpack it anywhere and run `./"Mega Man Legends"`. The archive holds `Mega Man Legends` (the program), `LICENSE`, `THIRD_PARTY_NOTICES.txt` and `README-FIRST.txt`, nothing else.
- Needs Linux on x86-64 with a desktop session and glibc 2.38 or newer (`README-FIRST.txt` names it; the release archive is built in the project's job image, not on the development machine: see the [release audit](release-audit-1.0.md#binary-delivery-12-01)).
- To build it yourself instead, follow the [build guide](building-from-your-disc.md) on the `v1.0-linux` tag.

## 1.0 Windows

- Download `mml-pc-1.0-windows-x86_64.zip` (and its `.sha256`). Unpack it into a folder you can keep writable and run `Mega Man Legends.exe` (the blue MML icon). Place your CHD at `disks\us\MEGAMAN_LEGENDS.chd` under the folder containing `Mega Man Legends.exe`, or select your image in the launcher’s Disc chooser. The notices include the MinGW-w64 runtime. [Windows port](pc-windows.md)
- Needs Windows on x86-64 (tested on Windows 11) and your own disc image.

## Differences measured against the original in PCSX-Redux

- The PC playthrough reaches the ending and returns to the title in 38 links without forged saves or overrides. The same routes completed all 38 legs in Redux. Sixteen endpoints matched and 22 differed. Among 14 investigated endpoints, nine differed first at pad delivery, with the PC one pass early, and five differed first in CD counts. At Clozer, CD-finish-12 occurs one pass early on PC. [Release status](playthrough/README.md#10-release-status) · [Clozer CD phase](pc-p9.md#clozers-cd-finish-12-the-stage-set-ups-cpu-time-m7-cdphase1)
- The PC graphics layer sends ordering-table work immediately. The PlayStation library can queue it behind a busy DMA transfer. The measured draw commands kept their order. The comparison did not measure VRAM during a queued display switch. [Graphics comparison](pc-port/libgpu-hle.md#documented-differences-and-what-is-still-open)
- Four earlier listening samples passed. The user’s S23 listening check at the release revision is the 1.0 audio sign-off. R-Q6 (user, 2026-11-29) records S20 as an acknowledged deviation in the game-over jingle comparison against Redux. The archived emulator comparison reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands within ±3 dB per channel. The opening KON gap is 735 samples on native and 747 on Redux (12 samples, 0.27 ms). The fresh Redux capture reached 149/166, with two additional left-channel misses from changes in its dry and wet components. The cause of those changes is open. [Listening results](pc-port/libsnd-libspu-stubs.md#listening-list-d9-s23) · [Reverb comparison](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).

## Credits

Mega Man Legends is by Capcom. Thanks to the psx-spx maintainers for the public hardware reference, The Cutting Room Floor for published names used in the decompilation, and the PCSX-Redux team for the emulator used in comparisons. Thanks to the SDL, libchdr, Dear ImGui, splat, old-gcc, maspsx and mkpsxiso contributors. [psx-spx](https://psx-spx.consoledev.net/) · [TCRF source-code findings](https://tcrf.net/Mega_Man_Legends/Source_Code) · [Dependency credits and licenses](release-audit-1.0.md)
