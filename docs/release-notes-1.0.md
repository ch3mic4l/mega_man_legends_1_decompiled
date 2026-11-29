# Mega Man Legends PC 1.0 release notes (draft)

- TODO(tag): release revision
- TODO(tag): release date

1.0 is a native Linux x86-64 port of the US PlayStation release of Mega Man Legends (NTSC-U, SLUS-00603). It keeps the original gameplay and menus. The release is a source checkout. Build it with your own disc image. The repository contains no game data. Windows support is planned for later. [Build guide](building-from-your-disc.md)

The project’s own work is [MIT-licensed](../LICENSE). The [release audit](release-audit-1.0.md) lists the third-party terms.

## Build and play

Follow the build guide to build `pc_game`, then use the player guide for first-time setup and controls. [Build from your own disc](building-from-your-disc.md) · [Player guide](playing.md)

- The desktop launcher opens on first start. Choose a CHD or raw BIN/CUE image and save your settings.
- Configure keyboard and gamepad controls, display and sound. The port saves settings and supports two persistent memory-card slots.
- Original CD timing is the default, including loading waits. [Player guide](playing.md) · [Release plan](PLAN.md#part-3-incremental-execution)

## Differences measured against the original in PCSX-Redux

- The PC playthrough reaches the ending and returns to the title in 38 links without forged saves or overrides. The same routes completed all 38 legs in Redux. Sixteen endpoints matched and 22 differed. Among 14 investigated endpoints, nine differed first at pad delivery, with the PC one pass early, and five differed first in CD counts. At Clozer, CD-finish-12 occurs one pass early on PC. [Release status](playthrough/README.md#10-release-status) · [Clozer CD phase](pc-p9.md#clozers-cd-finish-12-the-stage-set-ups-cpu-time-m7-cdphase1)
- The PC graphics layer sends ordering-table work immediately. The PlayStation library can queue it behind a busy DMA transfer. The measured draw commands kept their order. The comparison did not measure VRAM during a queued display switch. [Graphics comparison](pc-port.md#documented-differences-and-what-is-still-open)
- Four earlier listening samples passed. The user’s S23 listening check at the release revision is the 1.0 audio sign-off. R-Q6 (user, 2026-11-29) records S20 as an acknowledged deviation in the game-over jingle comparison against Redux. The archived emulator comparison reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands within ±3 dB per channel. The opening KON gap is 735 samples on native and 747 on Redux (12 samples, 0.27 ms). The fresh Redux capture reached 149/166, with two additional left-channel misses from changes in its dry and wet components. The cause of those changes is open. [Listening results](pc-port.md#listening-list-d9-s23) · [Reverb comparison](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).

## Credits

Mega Man Legends is by Capcom. Thanks to the psx-spx maintainers for the public hardware reference, The Cutting Room Floor for published names used in the decompilation, and the PCSX-Redux team for the emulator used in comparisons. Thanks to the SDL, libchdr, Dear ImGui, splat, old-gcc, maspsx and mkpsxiso contributors. [psx-spx](https://psx-spx.consoledev.net/) · [TCRF source-code findings](https://tcrf.net/Mega_Man_Legends/Source_Code) · [Dependency credits and licenses](release-audit-1.0.md)
