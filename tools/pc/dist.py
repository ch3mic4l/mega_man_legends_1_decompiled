#!/usr/bin/env python3
"""Build Linux tar.gz, Windows zip and macOS zip releases (`make dist-linux` / `make dist-windows` / `make dist-macos`;
docs/release-audit-1.0.md, "Release procedure").

    .venv/bin/python tools/pc/dist.py [--platform linux|windows|macos] [--version V] [--out DIR] [--no-sign] [--sign-identity ID]
    .venv/bin/python tools/pc/dist.py --check ARCHIVE                # only the allow-list check of an archive
    .venv/bin/python tools/pc/dist.py --check-exe EXE                # only the build-path check of one executable (ELF, PE or Mach-O)

Writes `build/dist/mml-pc-<version>-linux-x86_64.tar.gz` (and `<archive>.sha256`) holding one folder
`mml-pc-<version>-linux-x86_64/` with exactly: `Mega Man Legends` (the program), `THIRD_PARTY_NOTICES.txt`, `LICENSE` (the project's
MIT licence) and `README-FIRST.txt`. Windows uses `-windows-x86_64.zip`, `Mega Man Legends.exe` and its own README with the same notice
generator and gate. macOS (issue #15) uses `-macos-arm64.zip`: one top folder holding `Mega Man Legends.app` (built by
tools/pc/macos_app.py from the release `pc_game`), `THIRD_PARTY_NOTICES.txt`, `LICENSE` and `README-FIRST.txt`. Its Mach-O link
map comes from Apple ld `-map` (`-Wl,-map,FILE`); the app executable must be an arm64 (or universal) Mach-O executable. Code signing
is verified when `codesign` is present; Developer ID signing and notarization for public distribution are the release owner's
(no keys or profiles here). Nothing else: no disc data, no `asm/`, `extract/` or build intermediates. Only the Linux/Windows archive
member has the player's name (user 2026-12-04, m7-rel10name1): the build outputs stay `pc_game` / `pc_game.exe`, which the tools and
tests run; `--check` refuses an archive whose program is still called `pc_game` (the candidates from before the rename).

The shipped Linux program is the release program `build/pc/release/pc_game` (tools/pc/configure_pc.py `PCGAME_RELEASE`: compiled
with `-DPC_RELEASE` and no `PC_REPO_ROOT`, linked without debug sections; user ruling RP-Q2 (b), 2026-12-01), not the developer
build `build/pc/pc_game`, which bakes in the checkout path. The Windows zip likewise ships the release program
`build/win/release/pc_game.exe` (configure_win.py `PCGAME_RELEASE`, m7-relpath1fix1; m7-winproof1), not the developer
`build/win/pc_game.exe`.

Steps: (1) the platform's launcher must be up to date (`ninja -n` has no work; the make target builds it first), and the Windows
one must hold no PE link time (`check_link_time`);
(2) replay its link with `-Wl,-Map` and require byte-identical output, so the map describes the shipped binary;
(3) generate notices from that map; (4) write the platform README, including Linux's minimum glibc symbol version;
(5) write a deterministic archive (sorted members and fixed metadata); (6) check the shared four-file allow-list,
regular files, x86-64 ELF or PE executable, UTF-8 text, no PlayStation/disc headers and the 64 MiB member cap; no member
of either archive holds a build path (the checkout's root and the builder's home directory, as given and resolved, read at run
time: `build_paths`; searched as UTF-8 and, in a Windows zip, also as UTF-16LE); the Linux program's SDL3 dlopen notes
(`.note.dlopen`, FDO dlopen metadata) list every soname of `REQUIRED_DLOPEN` (`libdecor-0.so.0`: without it GNOME/Wayland shows
no title bar, m7-reldecor1; `libusb-1.0.so.0`: without it SDL's HIDAPI drives no USB pad through libusb, m7-rellibusb1). The member list (mode, size, sha256) and the archive's sha256 are printed.

Version: `--version`, else the platform's `v<version>-linux` or `v<version>-windows` tag on HEAD, else
`dev-<12-hex commit>`; `-dirty` is added when the tracked tree has changes. Warnings (printed, not fatal): an untagged or dirty
tree. A build path in the release binary or any archive member is a refusal (Linux m7-relpath1, Windows m7-winproof1). Exit 0 written and checked, 1 refused, 2 usage.
"""
import argparse
import gzip
import hashlib
import io
import json
import os
import re
import shlex
import subprocess
import sys
import tarfile
import stat
import shutil
import struct
import tempfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import macos_app  # noqa: E402
import notices  # noqa: E402

PLATFORM = "linux"
ARCH = "x86_64"
MAC_ARCH = "arm64"
# the program's name in the archives (user 2026-12-04, m7-rel10name1); the build outputs keep pc_game / pc_game.exe
RELEASE_NAME = "Mega Man Legends"
RELEASE_EXE = {"linux": RELEASE_NAME, "windows": RELEASE_NAME + ".exe"}
ALLOWED = (RELEASE_NAME, "THIRD_PARTY_NOTICES.txt", "LICENSE", "README-FIRST.txt")
EXECUTABLE = set(RELEASE_EXE.values())
# macOS: the .app bundle inside the zip, its exact allowed contents and its release executable
MAC_BUNDLE = RELEASE_NAME + ".app"
MAC_EXECUTABLE = f"Contents/MacOS/{macos_app.APP_EXECUTABLE}"
MAC_ARCHIVE_EXECUTABLE = f"{MAC_BUNDLE}/{MAC_EXECUTABLE}"
MAC_APP_REQUIRED = ("Contents/Info.plist", MAC_EXECUTABLE, "Contents/PkgInfo", "Contents/Resources/AppIcon.icns")
MAC_APP_OPTIONAL = ("Contents/_CodeSignature/CodeResources",)
MAC_APP_DIRS = (MAC_BUNDLE, f"{MAC_BUNDLE}/Contents", f"{MAC_BUNDLE}/Contents/MacOS",
                f"{MAC_BUNDLE}/Contents/Resources", f"{MAC_BUNDLE}/Contents/_CodeSignature")
MAC_DOCS = ("THIRD_PARTY_NOTICES.txt", "LICENSE", "README-FIRST.txt")
MAX_MEMBER = 64 << 20
# the sonames the Linux program's SDL3 must be able to load (its `.note.dlopen` lists them), with the build host's development
# package SDL's configure step needs to find each (it drops a missing one silently) and what the player loses without it
REQUIRED_DLOPEN = {
    "libdecor-0.so.0": ("libdecor-0-dev", "GNOME/Wayland shows no title bar"),                       # m7-reldecor1
    "libusb-1.0.so.0": ("libusb-1.0-0-dev", "SDL's HIDAPI drives no USB pad through libusb"),          # m7-rellibusb1
}
DLOPEN_NOTE_TYPE = 0x407C0C0A          # NT_FDO_DLOPEN_METADATA, owner "FDO" (systemd's ELF dlopen metadata spec)

README = """Mega Man Legends PC {version} (Linux x86-64)
=================================================

A native PC port of the US PlayStation release of Mega Man Legends (NTSC-U,
SLUS-00603), rebuilt from the project's decompiled C. Source revision:
{revision}.

This download contains no game data. You need your own copy of the game: a
disc image of the US release as a CHD file or a raw BIN/CUE pair. The game
reads the image read-only.

Files
-----
  Mega Man Legends         the game and its launcher
  LICENSE                  the project's own licence (MIT)
  THIRD_PARTY_NOTICES.txt  the licences of the libraries linked into the game
  README-FIRST.txt         this file

Needs
-----
  - Linux on x86-64 with glibc {glibc} or newer{glibc_example} (ldd --version
    prints yours)
  - a desktop session (X11 or Wayland), sound through PulseAudio/PipeWire or ALSA
  - your own US disc image (CHD or BIN/CUE)

First run
---------
  1. Unpack the archive anywhere and run ./"Mega Man Legends" (no arguments).
  2. The launcher opens. Under Disc, choose your CHD or CUE file. Start becomes
     available when the image is recognised as the US release.
  3. Set display, audio and controls if you like, then select Start. Your
     settings are saved and the game opens. For the game's name and icon in the
     dock and on the desktop, press "Add to app menu and desktop" in the
     launcher once. It adds a "Mega Man Legends" shortcut with the MML icon to
     your desktop folder; if GNOME shows it greyed out, right-click it and
     choose Allow Launching.
  4. At the title press Return (Start); the arrow keys move, Z is Cross.
     Escape or closing the window quits, F11 toggles fullscreen.

Settings are saved in $XDG_CONFIG_HOME/mml-pc/config.ini (else
~/.config/mml-pc/config.ini), memory cards in $XDG_DATA_HOME/mml-pc/
(else ~/.local/share/mml-pc/).

To run one session with a given image:
  ./"Mega Man Legends" --play --chd /path/to/your.chd   (or --cue /path/to/your.cue)

A check without a window (it opens the image and runs two frames, then exits):
  ./"Mega Man Legends" --play --headless --frames 2 --card1-scratch --chd /path/to/your.chd

If a window fails to open on X11 with a GLX error, try:
  SDL_VIDEO_DRIVER=x11 SDL_VIDEO_FORCE_EGL=1 SDL_RENDER_DRIVER=software ./"Mega Man Legends"

The project's player guide (docs/playing.md in the source) has the full
controls, options and troubleshooting.

Mega Man Legends is by Capcom. This is an unofficial fan project, not
affiliated with or endorsed by Capcom.
"""


README_WINDOWS = """Mega Man Legends PC {version} (Windows x86-64)
=================================================
Source revision: {revision}

This unofficial fan project contains no game data. Supply your own US
Mega Man Legends (NTSC-U SLUS-00603) disc image, read-only, as CHD or BIN/CUE.
Windows 10 or newer, x86-64. No separate MinGW runtime installation needed.

Files: "Mega Man Legends.exe", THIRD_PARTY_NOTICES.txt, LICENSE,
README-FIRST.txt.
The project is MIT licensed; linked libraries retain their own terms in
THIRD_PARTY_NOTICES.txt, including SDL3, ImGui, libchdr and MinGW-w64.

First run
---------
1. Expand the zip into a writable folder and open the folder inside it.
2. Put your CHD at disks\\us\\MEGAMAN_LEGENDS.chd beside "Mega Man Legends.exe"
   (create disks and us). For BIN/CUE, use the launcher's Disc chooser;
   retain every BIN referenced by the CUE beside it.
3. Double-click "Mega Man Legends.exe" (the blue MML icon). Choose your disc
   under Disc, adjust display, audio and controls, then Start. Return is
   Start, arrows move, Z is Cross; Escape quits and F11 toggles fullscreen.

The default data root is the folder containing the program, independent of
where it is started. Keep that folder writable: build holds output files.
--data-root DIR selects another existing data root with its own disks/us.
With HOME unset, settings and cards use %APPDATA%/mml-pc (config.ini,
card1.mcd, card2.mcd). An absolute HOME uses .config/mml-pc and
.local/share/mml-pc under HOME; absolute XDG_CONFIG_HOME / XDG_DATA_HOME
override those roots. Back up your cards.

A check from this folder in PowerShell (no window; exits after two frames):
  & ".\\Mega Man Legends.exe" --play --headless --frames 2 --card1-scratch
For a disc elsewhere add --chd 'C:\\path\\your.chd' (or --cue).

The source's docs/playing.md covers controls and troubleshooting.
Mega Man Legends is by Capcom; this project is not endorsed by Capcom.
"""


README_MACOS = """Mega Man Legends PC {version} (macOS {arch_title})
============================================
Source revision: {revision}

This unofficial fan project contains no game data. Supply your own US
Mega Man Legends (NTSC-U SLUS-00603) disc image, read-only, as CHD or BIN/CUE.
{arch_need}

Files
-----
  Mega Man Legends.app     the game and its launcher (double-click)
  LICENSE                  the project's own licence (MIT)
  THIRD_PARTY_NOTICES.txt  the licences of the libraries linked into the game
  README-FIRST.txt         this file

Expand the zip and either run "Mega Man Legends.app" from the folder or copy it
to Applications. It opens in the launcher by default.

First run
---------
  1. Choose your CHD or BIN/CUE file under Disc. Start becomes available when
     the image is recognised as the US release.
  2. Set display, audio and controls if you like, then select Start. Your
     settings are saved and the game opens. Return is Start, arrows move,
     Z is Cross; Escape quits and F11 toggles fullscreen.
  3. If macOS refuses to open the app, right-click it and choose Open. Public
     distribution requires Apple Developer ID signing and notarization; local
     builds are ad-hoc signed.

Settings are saved in ~/Library/Application Support/Mega Man Legends PC/
(config.ini, card1.mcd and card2.mcd). Back up your cards; --card1-scratch
leaves the persistent card untouched.

To run one session with a given image:
  open "Mega Man Legends.app" --args --play --chd /path/to/your.chd

A check without a window (it opens the image and runs two frames, then exits):
  open "Mega Man Legends.app" --args --play --headless --frames 2 --card1-scratch --chd /path/to/your.chd

The source's docs/playing-macos.md covers controls, options and troubleshooting.

Mega Man Legends is by Capcom. This is an unofficial fan project, not
affiliated with or endorsed by Capcom.
"""


# the README's example of a system with the binary's minimum glibc (user ruling RP-Q1 (a), 2026-12-01: the 1.0 binary is built on
# Ubuntu 26.04 and needs glibc 2.43); a minimum not listed gets no example
GLIBC_EXAMPLES = {"2.43": "Ubuntu 26.04"}


def normalize_macos_arch(value):
    """`arm64` (default), `x86_64` or `universal`; raises Refusal for anything else."""
    arch = (value or MAC_ARCH).strip().lower()
    if arch not in ("arm64", "x86_64", "universal"):
        raise Refusal(f"unsupported macOS architecture {value!r} (expected arm64, x86_64 or universal)")
    return arch


def macos_readme_arch(arch):
    """(heading label, minimum-system sentence) for the macOS README."""
    if arch == "universal":
        return "universal (arm64 + x86_64)", "Needs macOS 11.0 or newer on Apple silicon or Intel (universal arm64 + x86_64)."
    if arch == "x86_64":
        return "x86_64", "Needs macOS 11.0 or newer on an Intel Mac (x86_64)."
    return "arm64", "Needs macOS 11.0 or newer on Apple silicon (arm64)."


def macos_sdl_build(arch):
    """The SDL3 CMake build directory of a macOS architecture's slice (for notices.py --sdl-build)."""
    if arch == "universal":
        return ROOT / "build/pc-universal/arm64/sdl3"
    if arch == "x86_64":
        return ROOT / "build/pc-x86_64/sdl3"
    return ROOT / "build/pc/sdl3"


def glibc_example(glibc):
    distro = GLIBC_EXAMPLES.get(glibc)
    return f", e.g. {distro} or newer" if distro else ""


def build_paths():
    """The build paths no shipped file may hold: this checkout's root and the builder's home directory ($HOME, else ~), each as
    given and resolved, read now (never hard-coded); `/` and empty values are left out."""
    found = []
    for p in (str(ROOT), os.environ.get("HOME", ""), os.path.expanduser("~")):
        for q in (p, os.path.realpath(p) if p else ""):
            q = q.rstrip("/")
            if q and q not in found:
                found.append(q)
    return found


def embedded_paths(data, paths, wide=False):
    """The entries of `paths` that occur in `data` (bytes) as UTF-8, or with `wide` also as UTF-16LE (Windows wide strings)."""
    return [p for p in paths if p.encode() in data or (wide and p.encode("utf-16-le") in data)]


MH_MAGIC_64 = b"\xcf\xfa\xed\xfe"
MH_MAGIC = b"\xce\xfa\xed\xfe"
MH_MAGIC_64_BE = b"\xfe\xed\xfa\xcf"
MH_MAGIC_BE = b"\xfe\xed\xfa\xce"
FAT_MAGIC = 0xCAFEBABE
FAT_CIGAM = 0xBEBAFECA
FAT_MAGIC_64 = 0xCAFEBABF
FAT_CIGAM_64 = 0xBFBAFECA
CPU_NAMES = {0x0100000C: "arm64", 0x01000007: "x86_64", 0x0000000C: "arm", 0x00000007: "i386",
             0x0200000C: "arm64_32", 0x01000012: "ppc64", 0x00000012: "ppc"}
MH_EXECUTE = 2


def _macho_magic(data):
    return len(data) >= 4 and (data[:4] in (MH_MAGIC_64, MH_MAGIC, MH_MAGIC_64_BE, MH_MAGIC_BE)
                               or struct.unpack_from(">I", data, 0)[0] in (FAT_MAGIC, FAT_CIGAM, FAT_MAGIC_64, FAT_CIGAM_64))


def _thin_macho_arch(data, label):
    """(arch name, filetype) of one thin Mach-O image."""
    if len(data) < 28:
        raise Refusal(f"{label}: truncated Mach-O header")
    magic = data[:4]
    if magic == MH_MAGIC_64:
        endian, bits = "<", 64
    elif magic == MH_MAGIC:
        endian, bits = "<", 32
    elif magic == MH_MAGIC_64_BE:
        endian, bits = ">", 64
    elif magic == MH_MAGIC_BE:
        endian, bits = ">", 32
    else:
        raise Refusal(f"{label}: not a Mach-O executable")
    hdr = 32 if bits == 64 else 28
    if len(data) < hdr:
        raise Refusal(f"{label}: truncated Mach-O header")
    cpu, _sub, filetype, ncmds, sizeofcmds = struct.unpack_from(endian + "IIIII", data, 4)
    if hdr + sizeofcmds > len(data):
        raise Refusal(f"{label}: Mach-O load commands extend past the end of the file")
    return CPU_NAMES.get(cpu, f"cpu-0x{cpu:x}"), filetype


def macho_archs(data, label="<executable>"):
    """The architecture names of a Mach-O executable or universal/fat wrapper (e.g. ['arm64'] or ['x86_64', 'arm64']);
    raises Refusal when the data is not a Mach-O executable or a slice is malformed."""
    if not _macho_magic(data):
        raise Refusal(f"{label}: not a Mach-O executable")
    be = struct.unpack_from(">I", data, 0)[0]
    if be in (FAT_MAGIC, FAT_CIGAM, FAT_MAGIC_64, FAT_CIGAM_64):
        endian = ">" if be in (FAT_MAGIC, FAT_MAGIC_64) else "<"
        is64 = be in (FAT_MAGIC_64, FAT_CIGAM_64)
        if len(data) < 8:
            raise Refusal(f"{label}: truncated fat Mach-O header")
        nfat = struct.unpack_from(endian + "I", data, 4)[0]
        if nfat == 0:
            raise Refusal(f"{label}: fat Mach-O has no slices")
        arch_size = 32 if is64 else 20
        if 8 + nfat * arch_size > len(data):
            raise Refusal(f"{label}: truncated fat Mach-O header")
        archs = []
        for i in range(nfat):
            off = 8 + i * arch_size
            if is64:
                cpu, _sub, offset, size, _align, _res = struct.unpack_from(endian + "IIQQII", data, off)
            else:
                cpu, _sub, offset, size, _align = struct.unpack_from(endian + "IIIII", data, off)
            if offset + size > len(data) or size == 0:
                raise Refusal(f"{label}: fat Mach-O slice {i} lies outside the file")
            arch, filetype = _thin_macho_arch(data[offset:offset + size], f"{label} slice {i}")
            if filetype != MH_EXECUTE:
                raise Refusal(f"{label}: Mach-O slice {i} filetype {filetype} is not an executable")
            archs.append(arch)
        return archs
    arch, filetype = _thin_macho_arch(data, label)
    if filetype != MH_EXECUTE:
        raise Refusal(f"{label}: Mach-O filetype {filetype} is not an executable")
    return [arch]


def check_macho_arch(data, label, expected="arm64"):
    """Require a Mach-O executable for `label` with the archive's architecture: arm64 (a thin arm64 or a universal
    arm64/x86_64 image) or universal (both arm64 and x86_64); foreign architectures are refused. Returns the arch list."""
    archs = macho_archs(data, label)
    foreign = [a for a in archs if a not in ("arm64", "x86_64")]
    if foreign:
        raise Refusal(f"{label}: foreign Mach-O architecture {foreign[0]}")
    if expected == "universal":
        if not {"arm64", "x86_64"} <= set(archs):
            raise Refusal(f"{label}: not a universal arm64/x86_64 Mach-O executable (has {', '.join(archs)})")
    elif expected == "x86_64":
        if "x86_64" not in archs:
            raise Refusal(f"{label}: not an x86_64 Mach-O executable (has {', '.join(archs)})")
    elif "arm64" not in archs:
        raise Refusal(f"{label}: not an arm64 Mach-O executable (has {', '.join(archs)})")
    return archs


def exe_kind(data):
    """'ELF' (x86-64), 'PE' (an MZ image whose e_lfanew points at `PE\\0\\0` with machine x86-64), 'Mach-O' or None."""
    if data[:4] == b"\x7fELF" and len(data) > 19 and data[4] == 2 and data[18:20] == b"\x3e\x00":
        return "ELF"
    if data[:2] == b"MZ" and len(data) >= 0x40:
        pe = int.from_bytes(data[0x3C:0x40], "little")
        if data[pe:pe + 4] == b"PE\0\0" and data[pe + 4:pe + 6] == b"\x64\x86":
            return "PE"
    if _macho_magic(data):
        return "Mach-O"
    return None


def check_exe(path, forbidden=None, expected="arm64"):
    """`--check-exe` (m7-relpath1fix1; RP-Q2 (b) covers both release binaries): a release executable (build/pc/release/pc_game or the
    Windows build/win/release/pc_game.exe, which `make dist-windows` ships since m7-winproof1) is an x86-64 ELF or PE image
    (or a macOS arm64/x86_64/universal Mach-O executable, issue #15/#24) holding none of `forbidden` (default `build_paths()`),
    searched as UTF-8 and as UTF-16LE (Windows wide strings). `expected` is `arm64`, `x86_64` or `universal` (which requires both
    slices). Returns (kind, the paths searched); raises Refusal."""
    forbidden = build_paths() if forbidden is None else forbidden
    data = Path(path).read_bytes()
    kind = exe_kind(data)
    if kind is None:
        raise Refusal(f"{path}: not an x86-64 ELF or PE executable")
    if kind == "Mach-O":
        check_macho_arch(data, str(path), expected)
    found = embedded_paths(data, forbidden, wide=True)
    if found:
        raise Refusal(f"{path} holds the build path {found[0]}: a release build bakes in no checkout or home path")
    return kind, forbidden


class Refusal(Exception):
    pass


def dlopen_sonames(data):
    """The sonames an x86-64 little-endian ELF's `.note.dlopen` section lists (FDO dlopen metadata: notes of owner "FDO", type
    DLOPEN_NOTE_TYPE, each a JSON array of {"soname": [...], ...}); None when the image has no such section. Raises Refusal on a
    malformed header, section table or note."""
    def bad(why):
        return Refusal(f".note.dlopen: {why}")
    if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        raise bad("not a 64-bit little-endian ELF image")
    shoff, = struct.unpack_from("<Q", data, 0x28)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x3A)
    if shnum == 0:
        return None
    if shentsize < 64 or shstrndx >= shnum or shoff + shnum * shentsize > len(data):
        raise bad("the section header table lies outside the file")
    sections = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * shentsize) for i in range(shnum)]
    str_off, str_size = sections[shstrndx][4], sections[shstrndx][5]
    if str_off + str_size > len(data):
        raise bad("the section name table lies outside the file")
    names = data[str_off:str_off + str_size]
    found = None
    for sh_name, sh_type, _flags, _addr, off, size, _link, _info, align, _entsize in sections:
        end = names.find(b"\0", sh_name)
        if sh_name >= len(names) or end < 0 or names[sh_name:end] != b".note.dlopen":
            continue
        if off + size > len(data):
            raise bad("the section lies outside the file")
        found = set() if found is None else found
        pad = 8 if align == 8 else 4
        note, pos = data[off:off + size], 0
        while pos + 12 <= len(note):
            namesz, descsz, ntype = struct.unpack_from("<III", note, pos)
            name_at = pos + 12
            desc_at = name_at + -(-namesz // pad) * pad
            pos = desc_at + -(-descsz // pad) * pad
            if desc_at + descsz > len(note):
                raise bad("a note runs past the section's end")
            if note[name_at:name_at + namesz].rstrip(b"\0") != b"FDO" or ntype != DLOPEN_NOTE_TYPE:
                continue
            try:
                entries = json.loads(note[desc_at:desc_at + descsz].rstrip(b"\0").decode("utf-8"))
                for entry in entries:
                    found.update(entry["soname"])
            except (ValueError, TypeError, KeyError) as e:
                raise bad(f"a note's JSON cannot be read ({e})")
    return found


def check_dlopen(name, data, required=REQUIRED_DLOPEN):
    """Refuse a Linux release program whose SDL3 dlopen notes lack one of `required` (m7-reldecor1, m7-rellibusb1). Returns the sonames found."""
    sonames = dlopen_sonames(data)
    if sonames is None:
        raise Refusal(f"{name}: no .note.dlopen section: cannot show that its SDL3 loads {', '.join(required)}")
    missing = [s for s in required if s not in sonames]
    if missing:
        why = "; ".join(f"without {s} {REQUIRED_DLOPEN[s][1]} (the build host needs {REQUIRED_DLOPEN[s][0]})"
                        if s in REQUIRED_DLOPEN else f"no {s}" for s in missing)
        raise Refusal(f"{name}: its SDL3 dlopen notes (.note.dlopen) lack {', '.join(missing)}: {why} "
                      "(tools/mjs/Containerfile, tools/pc/build_sdl3.py)")
    return sonames


def check_link_time(path):
    """Refuse a Windows executable whose PE header holds a link time: the zip would differ on every build (m7-winrepro2).
    The release link leaves it 0 (configure_win.py, `--no-insert-timestamp`)."""
    data = Path(path).read_bytes()
    if exe_kind(data) != "PE":
        raise Refusal(f"{path}: not an x86-64 PE executable")
    pe = int.from_bytes(data[0x3C:0x40], "little")
    if pe >= len(data) or len(data) < pe + 12:                  # m7-distpe1: a cut-short field would read as stamp 0
        raise Refusal(f"{path}: the PE header is truncated before the end of its TimeDateStamp")
    stamp = int.from_bytes(data[pe + 8:pe + 12], "little")      # COFF header TimeDateStamp
    if stamp:
        raise Refusal(f"{path} holds the PE link time {stamp:#010x}, not 0: the release link needs -Wl,--no-insert-timestamp")


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, **kw)


def git(*args):
    r = run(["git", *args])
    return r.stdout.strip() if r.returncode == 0 else ""


def version_info(explicit, platform=PLATFORM):
    sha = git("rev-parse", "HEAD")
    dirty = bool(git("status", "--porcelain", "--untracked-files=no"))
    tag = git("describe", "--tags", "--exact-match", "--match", f"v*-{platform}", "HEAD")
    warnings = []
    if explicit:
        version = explicit
    elif tag:
        version = re.sub(rf"^v|-{platform}$", "", tag)
    else:
        version = f"dev-{sha[:12]}"
        warnings.append(f"HEAD has no v*-{platform} tag: version {version}")
    if dirty:
        version += "-dirty"
        warnings.append("the tracked tree has uncommitted changes")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]*", version):
        raise Refusal(f"version {version!r}: letters, digits and . _ + - only")
    revision = sha + (" (with uncommitted changes)" if dirty else "")
    return version, revision, warnings


def game_paths(platform, arch=None):
    """(the shipped executable, its ninja file): the release programs (RP-Q2 (b)), Linux build/pc/release/pc_game (m7-relpath1),
    Windows build/win/release/pc_game.exe (m7-relpath1fix1; shipped since m7-winproof1), macOS build/pc/release/pc_game for
    arm64 (the release program copied into the .app bundle) or build/pc-universal/release/pc_game for universal (#24)."""
    if platform == "windows":
        return ROOT / "build/win/release/pc_game.exe", ROOT / "build/win/build.ninja"
    if platform == "macos" and normalize_macos_arch(arch) != "arm64":
        arch = normalize_macos_arch(arch)
        base = "build/pc-universal" if arch == "universal" else "build/pc-x86_64"
        return ROOT / base / "release/pc_game", ROOT / base / "build.ninja"
    return ROOT / "build/pc/release/pc_game", ROOT / "build/pc/build.ninja"


def up_to_date(platform=PLATFORM, arch=None):
    game, ninja = game_paths(platform, arch) if platform == "macos" and arch not in (None, "arm64") else game_paths(platform)
    target = str(game.relative_to(ROOT))
    if not game.is_file() or not ninja.is_file():
        make_target = {"windows": "win", "macos": "mac"}.get(platform, "pc")
        raise Refusal(f"{target} is missing: run make {make_target} first (make dist-{platform} does)")
    r = run(["ninja", "-f", str(ninja.relative_to(ROOT)), "-n", target])
    if r.returncode != 0 or "no work to do" not in r.stdout:
        raise Refusal(f"{target} is not up to date: rebuild first")


def _relink_one(game, ninja, work, platform, mapf, out, label=""):
    """Replay one link with a map into `out`; refuse when it differs from `game`."""
    target = game.relative_to(ROOT).as_posix()
    r = run(["ninja", "-f", ninja.relative_to(ROOT).as_posix(), "-t", "commands", target])
    if r.returncode != 0 or not r.stdout.strip():
        raise Refusal(f"cannot read {target}'s link command")
    cmd = r.stdout.strip().splitlines()[-1]
    needle = f" -o {target} "
    if needle not in cmd:
        raise Refusal(f"link command has no {needle!r}")
    if platform == "macos":
        out.parent.mkdir(parents=True, exist_ok=True)
        flag = f"-Wl,-map,{shlex.quote(str(mapf))}"
    else:
        out.parent.mkdir(parents=True, exist_ok=True)
        flag = f"-Wl,-Map={shlex.quote(str(mapf))}"
    cmd = cmd.replace(needle, f" -o {shlex.quote(str(out))} {flag} ", 1)
    r = subprocess.run(["sh", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
    flag_label = "-map" if platform == "macos" else "-Map"
    if r.returncode != 0:
        raise Refusal(f"the relink with {flag_label} failed:\n" + r.stderr[-2000:])
    if out.read_bytes() != game.read_bytes():
        raise Refusal(f"the relink with {flag_label} differs from {target}: map does not describe shipped binary")


def relink_with_map(work, platform=PLATFORM, arch=None):
    """Replay the exact link with a map; refuse a binary differing from the shipped one.

    Linux/Windows use GNU ld `-Wl,-Map=FILE`; macOS uses Apple ld `-Wl,-map,FILE`. On macOS the output keeps the shipped
    executable's basename in a subfolder of `work`: Apple ld derives LC_UUID from the output basename, so a different
    basename would produce a different binary and a false refusal. A universal binary relinks each thin slice with a map,
    checks both against their slice binaries, then lipo's the relinked slices and checks the result against the shipped
    universal binary; the arm64 slice's map is returned for the notices (same source set for both slices)."""
    arch = normalize_macos_arch(arch) if platform == "macos" else None
    if platform == "macos" and arch == "universal":
        shipped, _ = game_paths("macos", "universal")
        universal_dir = shipped.parent.parent
        maps = []
        outs = []
        for slice_arch in ("arm64", "x86_64"):
            base = universal_dir / slice_arch
            game, ninja = base / "release/pc_game", base / "build.ninja"
            mapf = work / ("pc_game.macho.map" if slice_arch == "arm64" else "pc_game-x86_64.macho.map")
            out = work / "relink" / slice_arch / game.name
            _relink_one(game, ninja, work, platform, mapf, out)
            maps.append(mapf)
            outs.append(out)
        combined = work / "relink" / shipped.name
        r = subprocess.run(["lipo", "-create", *(str(o) for o in outs), "-output", str(combined)],
                           cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            raise Refusal("the universal lipo replay failed:\n" + r.stderr[-2000:])
        if combined.read_bytes() != shipped.read_bytes():
            raise Refusal(f"the universal lipo replay differs from {shipped.relative_to(ROOT).as_posix()}: map does not describe shipped binary")
        for out in [combined, *outs]:
            try:
                out.unlink()
            except OSError:
                pass
        for folder in (work / "relink" / "arm64", work / "relink" / "x86_64", work / "relink"):
            try:
                folder.rmdir()
            except OSError:
                pass
        return maps[0]
    game, ninja = game_paths(platform, arch) if platform == "macos" and arch not in (None, "arm64") else game_paths(platform)
    mapf = work / (game.name + (".macho.map" if platform == "macos" else ".map"))
    out = work / "relink" / game.name if platform == "macos" else work / (game.name + ".relink")
    _relink_one(game, ninja, work, platform, mapf, out)
    out.unlink()
    if platform == "macos":
        try:
            out.parent.rmdir()
        except OSError:
            pass
    return mapf

def min_glibc(path):
    r = run(["objdump", "-T", str(path)])
    vers = {tuple(int(x) for x in v.split(".")) for v in re.findall(r"GLIBC_(\d+(?:\.\d+)+)", r.stdout)}
    if r.returncode != 0 or not vers:
        raise Refusal("cannot read pc_game's glibc symbol versions (objdump -T)")
    return ".".join(map(str, max(vers)))


def member_mode(name):
    """0755 for an archive program/executable member, else 0644."""
    return 0o755 if name in EXECUTABLE or name == MAC_ARCHIVE_EXECUTABLE else 0o644


def build_archive(path, top, files, mtime):
    """A deterministic .tar.gz: one top folder, members sorted, owner 0, mode 0755/0644, the given mtime."""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w", format=tarfile.PAX_FORMAT) as tar:
        d = tarfile.TarInfo(top)
        d.type, d.mode, d.mtime = tarfile.DIRTYPE, 0o755, mtime
        tar.addfile(d)
        for name in sorted(files):
            data = files[name]
            ti = tarfile.TarInfo(f"{top}/{name}")
            ti.size, ti.mode, ti.mtime = len(data), member_mode(name), mtime
            tar.addfile(ti, io.BytesIO(data))
    with open(path, "wb") as f, gzip.GzipFile(filename="", fileobj=f, mode="wb", mtime=0, compresslevel=9) as gz:
        gz.write(buf.getvalue())


def build_zip(path, top, files, mtime):
    """Sorted members, fixed UTC timestamps and permissions; no host metadata."""
    date = time.gmtime(max(315532800, mtime))[:6]
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in sorted(files):
            info = zipfile.ZipInfo(f"{top}/{name}", date_time=date)
            info.create_system = 3
            info.external_attr = (stat.S_IFREG | member_mode(name)) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, files[name], compresslevel=9)


def archive_members(path, is_zip):
    if is_zip:
        with zipfile.ZipFile(path) as z:
            for info in z.infolist():
                mode = info.external_attr >> 16
                regular = not info.is_dir() and stat.S_IFMT(mode) in (0, stat.S_IFREG)
                if info.file_size > MAX_MEMBER:
                    raise Refusal(f"{info.filename}: over the {MAX_MEMBER >> 20} MiB member cap")
                yield info.filename.rstrip("/"), info.is_dir(), regular, mode & 0o777, z.read(info)
    else:
        with tarfile.open(path, "r:gz") as tar:
            for ti in tar:
                if ti.size > MAX_MEMBER:
                    raise Refusal(f"{ti.name}: over the {MAX_MEMBER >> 20} MiB member cap")
                yield ti.name, ti.isdir(), ti.isreg(), ti.mode, tar.extractfile(ti).read() if ti.isreg() else b""


def check_macos_archive(path, forbidden):
    """The allow-list and bundle gate for a macOS zip: one top folder holding `Mega Man Legends.app` (verified with
    tools/pc/macos_app.py, its Mach-O executable arm64 or universal, signed if `codesign` is available) plus the three
    text files; no other member, no build path. Returns [(mode, size, sha256, name)]."""
    m = re.fullmatch(r"mml-pc-(.+)-macos-(arm64|universal)\.zip", path.name)
    if not m:
        raise Refusal(f"{path.name}: not a mml-pc-<version>-macos-arm64.zip or -macos-universal.zip name")
    expected_arch = m.group(2)
    top = path.name[:-len(".zip")]
    bundle_prefix = MAC_BUNDLE + "/"
    required = set(MAC_DOCS) | {bundle_prefix + rel for rel in MAC_APP_REQUIRED}
    allowed = required | {bundle_prefix + rel for rel in MAC_APP_OPTIONAL}
    rows, seen, bundle_data = [], set(), {}
    for member, directory, regular, mode, data in archive_members(path, True):
        if member == top:
            if not directory:
                raise Refusal(f"{member}: the top entry is not a folder")
            continue
        if not member.startswith(top + "/"):
            raise Refusal(f"{member}: not on the allow-list ({top}/ + {MAC_BUNDLE}/..., {', '.join(MAC_DOCS)})")
        name = member[len(top) + 1:]
        if name not in allowed and not (directory and name in MAC_APP_DIRS):
            raise Refusal(f"{member}: not on the allow-list ({top}/ + {MAC_BUNDLE}/..., {', '.join(MAC_DOCS)})")
        if directory:
            if name in MAC_APP_DIRS:
                continue
            raise Refusal(f"{member}: not a regular file")
        if not regular:
            raise Refusal(f"{member}: not a regular file")
        if name in seen:
            raise Refusal(f"{member}: twice in the archive")
        seen.add(name)
        if name == bundle_prefix + MAC_EXECUTABLE:
            if not mode & 0o100:
                raise Refusal(f"{member}: not executable")
            check_macho_arch(data, member, expected_arch)
        elif name == bundle_prefix + "Contents/PkgInfo":
            if data != b"APPL????":
                raise Refusal(f"{member}: PkgInfo is not APPL????")
        elif name in MAC_DOCS:
            try:
                data.decode("utf-8")
            except UnicodeDecodeError:
                raise Refusal(f"{member}: not UTF-8 text")
        if data[:8] == b"PS-X EXE" or data[0x8001:0x8006] == b"CD001" or data[0x9311:0x9316] == b"CD001":
            raise Refusal(f"{member}: a PlayStation executable or disc image header")
        found = embedded_paths(data, forbidden)
        if found:
            raise Refusal(f"{member}: holds the build path {found[0]} (the checkout's root or the builder's home directory)")
        rows.append((oct(mode), len(data), hashlib.sha256(data).hexdigest(), member))
        if name.startswith(bundle_prefix):
            bundle_data[name[len(bundle_prefix):]] = data
    missing = sorted(n for n in required if n not in seen)
    if missing:
        raise Refusal(f"missing from the archive: {', '.join(missing)}")
    if not bundle_data:
        raise Refusal("the archive holds no app bundle")
    with tempfile.TemporaryDirectory(prefix="mml-mac-check-") as tmp:
        bundle = Path(tmp) / MAC_BUNDLE
        for rel, data in bundle_data.items():
            dest = bundle / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
            os.chmod(dest, 0o755 if rel == MAC_EXECUTABLE else 0o644)
        try:
            macos_app.verify_bundle(bundle)
        except (macos_app.BuildError, OSError) as e:
            raise Refusal(f"{MAC_BUNDLE}: {e}")
    return rows


def macos_bundle_files(bundle):
    """{relative path inside the archive's app folder: bytes} for every file in the built .app bundle."""
    bundle = Path(bundle)
    if not bundle.is_dir():
        raise Refusal(f"{bundle}: not an .app bundle folder")
    files = {}
    for p in sorted(bundle.rglob("*")):
        if p.is_symlink():
            raise Refusal(f"{p}: symbolic link in the app bundle")
        if p.is_dir():
            continue
        files[f"{MAC_BUNDLE}/{p.relative_to(bundle).as_posix()}"] = p.read_bytes()
    return files


def macos_signature(bundle):
    """A short description of the bundle's code signature (for the packaging log): ad-hoc / Developer ID / unsigned."""
    tool = shutil.which("codesign")
    if not tool:
        return "unsigned (codesign not found)"
    r = subprocess.run([tool, "-dv", "--verbose=2", str(bundle)], capture_output=True, text=True)
    if r.returncode != 0:
        return "unsigned"
    info = r.stderr + r.stdout
    if "Signature=adhoc" in info:
        return "ad-hoc signed"
    if "Authority=Developer ID Application" in info:
        return "Developer ID signed"
    return "signed"


def package_macos(a):
    """`--platform macos`: build the app bundle from the release program, notices from the Mach-O link map, and the
    deterministic zip (reproducible metadata; no build/host path). Supports arm64 (default) and universal (arm64 +
    x86_64); a universal archive is named `mml-pc-<version>-macos-universal.zip` and requires both slices."""
    arch = normalize_macos_arch(getattr(a, "arch", None))
    if arch not in ("arm64", "universal"):
        raise Refusal(f"macOS packaging supports --arch arm64 or universal (got {arch}); x86_64 is covered by --check-exe")
    if arch == "arm64":
        game_path, _ = game_paths("macos")
        up_to_date("macos")
    else:
        game_path, _ = game_paths("macos", arch)
        up_to_date("macos", arch)
    version, revision, warnings = version_info(a.version, "macos")
    work = a.out / ("work-macos" if arch == "arm64" else f"work-macos-{arch}")
    work.mkdir(parents=True, exist_ok=True)
    mapf = relink_with_map(work, "macos") if arch == "arm64" else relink_with_map(work, "macos", arch)
    notice = work / "THIRD_PARTY_NOTICES.txt"
    notice_argv = ["--map", str(mapf), "--platform", "macos", "--arch", arch,
                   "--sdl-build", str(macos_sdl_build(arch)), "--out", str(notice)]
    if notices.main(notice_argv) != 0:
        raise Refusal("tools/pc/notices.py refused (above)")
    game = game_path.read_bytes()
    target = game_path.relative_to(ROOT)
    archs = check_macho_arch(game, str(target), arch)
    print(f"dist: Mach-O check: {target} is a {'/'.join(sorted(archs))} Mach-O executable ({arch})")
    found = embedded_paths(game, build_paths())
    if found:
        raise Refusal(f"{target} holds the build path {found[0]}: a release build bakes in no checkout or home path")
    print(f"dist: path check: {target} holds none of {len(build_paths())} build path(s) (checkout root, home)")
    bundle = macos_app.build_bundle(game_path, work / "bundle", version=version,
                                    sign=False, quiet=True, required_arch=arch)
    macos_app.verify_bundle(bundle)
    if (bundle / "Contents/MacOS" / macos_app.APP_EXECUTABLE).read_bytes() != game:
        raise Refusal("the app bundle executable differs from the release program")
    if not a.no_sign:
        macos_app.sign_bundle(bundle, a.sign_identity)
        macos_app.verify_bundle(bundle)
    if a.no_sign:
        print("dist: code sign check: skipped (--no-sign)")
    else:
        status = macos_signature(bundle)
        print(f"dist: code sign check: {MAC_BUNDLE} is {status}")
        if "signed" not in status or "unsigned" in status:
            print("dist: warning: the app bundle is not signed (codesign unavailable or signing skipped); "
                  "public distribution needs Developer ID signing and notarization", file=sys.stderr)
    arch_title, arch_need = macos_readme_arch(arch)
    files = {
        "THIRD_PARTY_NOTICES.txt": notice.read_bytes(),
        "LICENSE": (ROOT / "LICENSE").read_bytes(),
        "README-FIRST.txt": README_MACOS.format(version=version, revision=revision, arch_title=arch_title,
                                                 arch_need=arch_need).encode(),
        **macos_bundle_files(bundle),
    }
    top = f"mml-pc-{version}-macos-{arch}"
    archive = a.out / (top + ".zip")
    mtime = int(git("log", "-1", "--format=%ct") or 0)
    build_zip(archive, top, files, mtime)
    print(f"dist: wrote {archive.relative_to(ROOT) if archive.resolve().is_relative_to(ROOT) else archive} "
          f"(version {version}, revision {revision}, platform macos, arch {arch})")
    digest = print_check(archive)
    Path(f"{archive}.sha256").write_text(f"{digest}  {archive.name}\n")
    for w in warnings:
        print(f"dist: warning: {w}")
    return 0

def check_archive(path, forbidden=None):
    """The shared allow-list gate for Linux tarballs, Windows zips and macOS zips; no member holds one of `forbidden` (default
    `build_paths()`; Linux m7-relpath1, Windows m7-winproof1 which also searches UTF-16LE). Returns [(mode, size, sha256, name)];
    raises Refusal on the first problem."""
    forbidden = build_paths() if forbidden is None else forbidden
    if "-macos-" in path.name and path.name.endswith(".zip"):
        return check_macos_archive(path, forbidden)
    windows = path.name.endswith("-windows-x86_64.zip")
    platform, suffix = ("windows", ".zip") if windows else ("linux", ".tar.gz")
    if not re.fullmatch(rf"mml-pc-(.+)-{platform}-{ARCH}{re.escape(suffix)}", path.name):
        raise Refusal(f"{path.name}: not a mml-pc-<version>-{platform}-{ARCH}{suffix} name")
    top = path.name[:-len(suffix)]
    executable = RELEASE_EXE[platform]
    allowed = (executable, *ALLOWED[1:])
    rows, seen = [], set()
    for member, directory, regular, mode, data in archive_members(path, windows):
        if member == top:
            if not directory:
                raise Refusal(f"{member}: the top entry is not a folder")
            continue
        name = member[len(top) + 1:]
        if not member.startswith(top + "/") or name not in allowed:
            raise Refusal(f"{member}: not on the allow-list ({top}/ + {', '.join(allowed)})")
        if not regular:
            raise Refusal(f"{member}: not a regular file")
        if name in seen:
            raise Refusal(f"{member}: twice in the archive")
        seen.add(name)
        if name == executable:
            if windows:
                pe = int.from_bytes(data[0x3c:0x40], "little")
                if (len(data) < 64 or data[:2] != b"MZ" or pe < 64 or
                        data[pe:pe + 6] != b"PE\0\0\x64\x86" or data[pe + 24:pe + 26] != b"\x0b\x02"):
                    raise Refusal(f"{member}: not an x86-64 PE executable")
            elif len(data) < 20 or data[:5] != b"\x7fELF\x02" or data[18:20] != b"\x3e\x00":
                raise Refusal(f"{member}: not an x86-64 ELF executable")
            if not windows and not mode & 0o100:
                raise Refusal(f"{member}: not executable")
            if not windows:
                check_dlopen(member, data)
        else:
            try:
                data.decode("utf-8")
            except UnicodeDecodeError:
                raise Refusal(f"{member}: not UTF-8 text")
        if data[:8] == b"PS-X EXE" or data[0x8001:0x8006] == b"CD001" or data[0x9311:0x9316] == b"CD001":
            raise Refusal(f"{member}: a PlayStation executable or disc image header")
        found = embedded_paths(data, forbidden, wide=windows)
        if found:
            raise Refusal(f"{member}: holds the build path {found[0]} (the checkout's root or the builder's home directory)")
        rows.append((oct(mode), len(data), hashlib.sha256(data).hexdigest(), member))
    missing = [n for n in allowed if n not in seen]
    if missing:
        raise Refusal(f"missing from the archive: {', '.join(missing)}")
    return rows


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def print_check(path):
    rows = check_archive(path)
    for mode, size, sha, name in rows:
        print(f"dist: {mode:>6} {size:>10} {sha}  {name}")
    digest = sha256_file(path)
    print(f"dist: OK {path.name} {path.stat().st_size} bytes sha256 {digest} ({len(rows)} files, all on the allow-list)")
    return digest


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", help="the version in the archive name (default: the platform tag on HEAD, else dev-<sha>)")
    ap.add_argument("--out", type=Path, default=ROOT / "build/dist", help="output folder (default build/dist)")
    ap.add_argument("--check", type=Path, metavar="ARCHIVE", help="only check an existing archive")
    ap.add_argument("--platform", choices=("linux", "windows", "macos"), default="linux")
    ap.add_argument("--arch", choices=("arm64", "x86_64", "universal"), default=None,
                    help="macOS only: package arm64 (default) or universal (arm64+x86_64); with --check-exe, require "
                         "arm64 (default), x86_64 or universal (both slices)")
    ap.add_argument("--no-sign", action="store_true", help="macOS only: skip codesign of the app bundle")
    ap.add_argument("--sign-identity", default="-", help="macOS only: codesign identity (default - ad-hoc)")
    ap.add_argument("--check-exe", type=Path, metavar="EXE", help="only the build-path check of one executable (ELF, PE or Mach-O, "
                    "e.g. build/win/release/pc_game.exe)")
    a = ap.parse_args(argv)
    try:
        if a.check_exe:
            expected = a.arch or "arm64"
            if expected not in ("arm64", "x86_64", "universal"):
                raise Refusal(f"unsupported --arch {expected!r}")
            kind, paths = check_exe(a.check_exe, expected=expected)
            print(f"dist: path check: {a.check_exe} ({kind}{', arch ' + expected if kind == 'Mach-O' else ''}) holds none of "
                  f"{len(paths)} build path(s) (checkout root, home; UTF-8{'' if kind == 'Mach-O' else ' and UTF-16LE'})")
            return 0
        if a.check:
            print_check(a.check)
            return 0
        platform = a.platform
        if platform == "macos":
            return package_macos(a)
        game_path, _ = game_paths(platform)
        executable = RELEASE_EXE[platform]
        up_to_date(platform)
        if platform == "windows":
            check_link_time(game_path)
            print(f"dist: link time check: {game_path.name} has no PE link time")
        version, revision, warnings = version_info(a.version, platform)
        work = a.out / ("work-windows" if platform == "windows" else "work")
        work.mkdir(parents=True, exist_ok=True)
        mapf = relink_with_map(work, platform)
        notice = work / "THIRD_PARTY_NOTICES.txt"
        if notices.main(["--map", str(mapf), "--platform", platform, "--out", str(notice)]) != 0:
            raise Refusal("tools/pc/notices.py refused (above)")
        glibc = min_glibc(game_path) if platform == "linux" else ""
        game = game_path.read_bytes()
        target = game_path.relative_to(ROOT)
        windows = platform == "windows"
        found = embedded_paths(game, build_paths(), wide=windows)
        if found:
            raise Refusal(f"{target} holds the build path {found[0]}: a release build bakes in no checkout or home path")
        print(f"dist: path check: {target} holds none of {len(build_paths())} build path(s) (checkout root, home"
              f"{'; UTF-8 and UTF-16LE' if windows else ''})")
        if not windows:
            sonames = check_dlopen(str(target), game)
            print(f"dist: dlopen check: {target} lists {', '.join(REQUIRED_DLOPEN)} among its {len(sonames)} SDL3 dlopen soname(s)")
        files = {
            executable: game,
            "THIRD_PARTY_NOTICES.txt": notice.read_bytes(),
            "LICENSE": (ROOT / "LICENSE").read_bytes(),
            "README-FIRST.txt": (README_WINDOWS if platform == "windows" else README).format(
                version=version, revision=revision, glibc=glibc, glibc_example=glibc_example(glibc)).encode(),
        }
        top = f"mml-pc-{version}-{platform}-{ARCH}"
        archive = a.out / (top + (".zip" if platform == "windows" else ".tar.gz"))
        mtime = int(git("log", "-1", "--format=%ct") or 0)
        (build_zip if platform == "windows" else build_archive)(archive, top, files, mtime)
        print(f"dist: wrote {archive.relative_to(ROOT) if archive.resolve().is_relative_to(ROOT) else archive} "
              f"(version {version}, revision {revision}, platform {platform})")
        digest = print_check(archive)
        Path(f"{archive}.sha256").write_text(f"{digest}  {archive.name}\n")
        for w in warnings:
            print(f"dist: warning: {w}")
        return 0
    except (Refusal, OSError, tarfile.TarError, zipfile.BadZipFile) as e:
        print(f"dist: REFUSED: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
