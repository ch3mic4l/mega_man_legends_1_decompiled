## Launcher

The normal `pc_game` build includes the SDL3 and Dear ImGui launcher. Its C entry point
takes a caller-owned `PcUserConfig`, checks the disc image read-only and writes the config
on Start before returning control to the game. See [Launcher](../playing.md#launcher) for
entry rules, pages and controls.

The normal and ASan/UBSan builds share the static SDL3 install. In each tree,
`libimgui.a` contains the ImGui core and SDL3 backends. `pc_game` and
`pc_launcher_demo` link the C++ runtime statically. The demo uses a dedicated test
build of the launcher to drive input and supply an invented disc fixture. The
production game uses the real fingerprint check for every selected image.

`make pc-launcher-test` checks both builds under dummy video. The test covers
settings round trips, invalid disc gating, picker fallback, key and button capture,
keyboard and gamepad navigation, and Quit. The release check also compares
`build/pc/LICENSE.imgui.txt` with the upstream MIT notice.

