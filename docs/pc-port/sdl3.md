## SDL3

Release 3.4.16, source tarball `SDL3-3.4.16.tar.gz` from the official libsdl-org release (tag `release-3.4.16`), pinned by
sha256 in `tools/tools.lock` as `sdl3-src` (installed to `bin/sdl3-src` by `tools/fetch.py`, which `make tools` runs).
`tools/pc/build_sdl3.py` builds it with CMake + Ninja: Release, `SDL_SHARED=OFF`, `SDL_STATIC=ON`, tests, examples and docs
off, from the installed amd64 development packages (no apt, no sudo; Homebrew's prefix is ignored). SDL3's configure step
decides the backends from what is installed; `build/pc/sdl3/configure.log` has the list. The two optional features whose
development packages are deliberately not installed are switched off explicitly (`SDL_X11_XTEST=OFF`, `SDL_PIPEWIRE=OFF`;
configure otherwise fails on the missing XTEST package). libdecor is required on a desktop build (m7-reldecor1,
2026-12-05): on GNOME/Wayland the window's title bar exists only through libdecor (the compositor draws no server-side
decorations), and SDL's configure step drops libdecor without an error when `libdecor-0-dev` is missing, which is how the
1.0 candidate e0caf90bed (built in the MJS image, which lacked the package) lost its title bar. `build_sdl3.py` passes
`SDL_WAYLAND_LIBDECOR=ON` and `SDL_WAYLAND_LIBDECOR_SHARED=ON` and stops (exit 3) unless the configure summary reads
`(Wanted: ON): ON` for both (the CMake cache keeps an ON option even when the package is missing, so only the summary
counts); the headless farm build and the Windows build skip it. `tools/pc/dist.py` refuses a Linux release program whose
`.note.dlopen` lacks `libdecor-0.so.0`. libusb is required the same way (m7-rellibusb1, 2026-12-06): SDL's HIDAPI joystick
drivers reach some USB pads only through libusb, and the 1.0 release (built in the MJS image without `libusb-1.0-0-dev`) had
`SDL_HIDAPI_LIBUSB (Wanted: ON): OFF`; `build_sdl3.py` passes `SDL_HIDAPI_LIBUSB=ON` and `SDL_HIDAPI_LIBUSB_SHARED=ON` and
stops (exit 3) unless the summary reads ON for both, and `dist.py` refuses a program whose notes lack `libusb-1.0.so.0`.
Enabled here (3.4.16, configure log):

| | |
|---|---|
| Video | `dummy`, `offscreen`, `x11`, `wayland` (with libdecor), `kmsdrm` (x11, wayland, libdecor and kmsdrm load their libraries dynamically) |
| Audio | `alsa`, `pulseaudio`, `sndio` (all dynamic), `disk`, `dummy` (no PipeWire, no JACK) |
| Joystick | `hidapi` (with libusb, dynamic), `linux`, `virtual` |
| Camera | `v4l2`, `dummy` |
| Graphics | OpenGL, OpenGL ES, Vulkan |

Optional, not needed: `sudo apt install libpipewire-0.3-dev libxtst-dev` (simulated: 3 new packages, 0 removed, amd64 only)
would allow a native PipeWire audio backend and XTest input injection; the Pulse and ALSA backends work without them.
No i386 package is used. `build_sdl3.py` touches the install's declared outputs after `cmake --install` (which keeps the
source headers' old mtimes), so a second `make pc` is a ninja no-op.

