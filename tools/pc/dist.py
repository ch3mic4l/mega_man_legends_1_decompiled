#!/usr/bin/env python3
"""Build Linux tar.gz and Windows zip releases (`make dist-linux` / `make dist-windows`; docs/release-audit-1.0.md, "Release procedure").

    .venv/bin/python tools/pc/dist.py [--platform linux|windows] [--version V] [--out DIR]     # after `make pc`
    .venv/bin/python tools/pc/dist.py --check ARCHIVE                # only the allow-list check of an archive
    .venv/bin/python tools/pc/dist.py --check-exe EXE                # only the build-path check of one executable (ELF or PE)
    .venv/bin/python tools/pc/dist.py --check-whole EXE...           # only that no program is cut short (win_check.sh)

Writes `build/dist/mml-pc-<version>-linux-x86_64.tar.gz` (and `<archive>.sha256`) holding one folder
`mml-pc-<version>-linux-x86_64/` with exactly: `Mega Man Legends` (the program), `THIRD_PARTY_NOTICES.txt`, `LICENSE` (the project's
MIT licence) and `README-FIRST.txt`. Windows uses `-windows-x86_64.zip`, `Mega Man Legends.exe` and its own README with the same notice
generator and gate. Nothing else: no disc data, no `asm/`, `extract/` or build intermediates. Only the archive member has the player's
name (user 2026-12-04, m7-rel10name1): the build outputs stay `pc_game` / `pc_game.exe`, which the tools and tests run; `--check`
refuses an archive whose program is still called `pc_game` (the candidates from before the rename).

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
regular files, x86-64 ELF or PE executable, UTF-8 text, no PlayStation/disc headers and the member caps (64 MiB; 128 MiB for the
Windows program, whose file stores its zero-filled arrays; at most 21 MiB of either program in blocks that are not all zero,
`filled_bytes`: 14.6 MiB in the Windows program of 2.0-test4, 19.6 with the FSR kit); the archive is
read to its last byte (`read_archive`) and the program is whole (`cut_short`); LICENSE is the project's, and the readme is
ours for that version, line by line; the notices file has a section with the whole licence text, by its hash in `NOTICE_TEXTS`, for every component linked
into that program and nothing else (`notice_problems`: FSR 1 and the Vulkan headers when it holds them); no member
of either archive holds a build path (the checkout's root and the builder's home directory, as given and resolved, read at run
time: `build_paths`; searched as UTF-8 and, in a Windows zip, also as UTF-16LE); the Linux program's SDL3 dlopen notes
(`.note.dlopen`, FDO dlopen metadata) list every soname of `REQUIRED_DLOPEN` (`libdecor-0.so.0`: without it GNOME/Wayland shows
no title bar, m7-reldecor1; `libusb-1.0.so.0`: without it SDL's HIDAPI drives no USB pad through libusb, m7-rellibusb1). The member list (mode, size, sha256) and the archive's sha256 are printed.

Version: `--version`, else the platform's `v<version>-linux` or `v<version>-windows` tag on HEAD, else
`<version of config/pc_version.yaml>-<12-hex commit>`; `-dirty` is added when the tracked tree has changes. A given or tagged version must be the one
of config/pc_version.yaml, and the program must hold that version and this commit (tools/pc/version20.py): the archive's name, the readme and
`--version` cannot disagree. Warnings (printed, not fatal): an untagged or dirty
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
import struct
import tempfile
import time
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import notices  # noqa: E402
import version20  # noqa: E402

PLATFORM = "linux"
ARCH = "x86_64"
VERSION_RE = r"[A-Za-z0-9][A-Za-z0-9._+-]*"     # the version in an archive's name, when it is written and when it is checked
# the program's name in the archives (user 2026-12-04, m7-rel10name1); the build outputs keep pc_game / pc_game.exe
RELEASE_NAME = "Mega Man Legends"
RELEASE_EXE = {"linux": RELEASE_NAME, "windows": RELEASE_NAME + ".exe"}
ALLOWED = (RELEASE_NAME, "THIRD_PARTY_NOTICES.txt", "LICENSE", "README-FIRST.txt")

# The notices an archive must hold (m7-winvk20a), and the whole licence text of each (m7-winvk20afix1): the section's title line in
# tools/pc/notices.py -> the platforms whose programs hold the component, and the sha256 of the section's body (UTF-8, without the
# newlines at its end) for each text we ship. The hashes stand for the pinned sources' own licence files: tests/test_pc_dist.py
# compares them with those files. A pin bump that changes a licence text, or a link that takes in other SDL files ("Other notices"),
# is refused with the new hash until somebody has read the new text and entered it here.
BOTH = ("linux", "windows")
STB_MIT = "63acb1679af5e54b6243186deb27201e432b73ef872012e536879ccdd5a61e93"
NOTICE_TEXTS = {
    "SDL 3 (Simple DirectMedia Layer), zlib licence":
        (BOTH, ("3950363b7e154ce3ad0ef458255b8623c314eca4cc08ea247cc0df3cdfae739d",)),
    "HIDAPI (in SDL 3), used under its BSD-style licence option":
        (BOTH, ("94623b42f05ee3b25c293077402b35cdd53115011b0e9d599228441471f9410b",)),
    "yuv2rgb (in SDL 3), BSD-3-Clause":
        (BOTH, ("abdf36f61ea76a3c31fd24b6d8e1b4649538c185bcc1cf4956f2a169543837a8",)),
    "stb_image (in SDL 3), used under its MIT licence alternative": (BOTH, (STB_MIT,)),
    # one text per platform: the SDL files each program links (NOTICE_TEXTS_PLATFORM)
    "Other notices in the SDL 3 sources linked into this binary": (BOTH, ()),
    "libchdr, BSD-3-Clause":
        (BOTH, ("c1e5feefd50cac2ddb08020c674374480160413316edba70e70162cf21be3cbf",)),
    "dr_flac (in libchdr), public domain (Unlicense) or MIT No Attribution":
        (BOTH, ("d9dd1ea2752647ac5570a514c59125ce0cba4cdb9b6f6ee379f59a481603af29",)),
    "LZMA SDK 25.01 (in libchdr), public domain":
        (BOTH, ("06721414a6decad6d6677feb470f01f47126e154d895d85bc1e17628697715e5",)),
    "miniz 3.1 (in libchdr)":
        (BOTH, ("673e07706c41cd9c0ecf73507d554b5c93930a62fbd710a8802cc0e65862f6d3",)),
    "Zstandard 1.5.7 (in libchdr), used under its BSD licence option":
        (BOTH, ("2caa041c7859b01cfe525cdbf729bdc440b2e07e1a5273b2d01d4ef13c62ac69",)),
    "Dear ImGui, MIT licence":
        (BOTH, ("a6d19619bf56bba3145a5ca4a95c652572c016569c923afc166a86d64e7c9aef",)),
    "imstb_rectpack.h (stb, in Dear ImGui), used under its MIT licence alternative": (BOTH, (STB_MIT,)),
    "imstb_textedit.h (stb, in Dear ImGui), used under its MIT licence alternative": (BOTH, (STB_MIT,)),
    "imstb_truetype.h (stb, in Dear ImGui), used under its MIT licence alternative": (BOTH, (STB_MIT,)),
    "ProggyClean and ProggyForever fonts (embedded in Dear ImGui), MIT licence":
        (BOTH, ("c165ed6cb79782c3a0c571c7dc597e493d8e9156f25c12bfee65d970742a4f68",)),
    "GCC runtime libraries (libstdc++, libgcc), GPLv3 with the GCC Runtime Library Exception":
        (BOTH, ("f130d9ea1a943d4c29b71d85c0dffc5d2eaa7737bb82af13a4856c508588deae",)),
    "GNU C Library start files and libc_nonshared.a, LGPL-2.1+ with the link exception":
        (("linux",), ("3fe66c343c2138022a5f1bf7c8d6a16646ac458edfc02d0bc2e945582648fc73",      # the pinned bin/glibc-link-exception
                      "1faf85c2a26ccc42e7d4ee9b72958feaeb10b95523628fd21ade216893496989")),    # a Debian/Ubuntu host's libc6 copyright
    "MinGW-w64 runtime (CRT, winpthreads, import libraries), linked statically":
        (("windows",), ("54cf5a4597d31b107874c9befb2620773ce49e8143d1d3c56efa073fe1c767d2",)),
    "FidelityFX Super Resolution 1 (ported to C), MIT licence":
        (BOTH, ("6cee007fbc50223fdd43e2b0a8d7db7297d9232ade1272c25cb0c60341285070",)),
    'Vulkan-Headers (Khronos Group), used under the MIT licence of its "Apache-2.0 OR MIT" choice':
        (BOTH, ("c76ffb344eeff1d5330c37c60bde1d23134f61de752c103c494f61058a7a490c",)),
    "FidelityFX SDK (MIT-listed sources)":
        (BOTH, ("30c46a1681f93069bf4aa86112514d4ed60936f3d8dc66cfbb10894cd35c3432",)),
    "miniz 3.0.2 (FidelityFX backend)":
        (BOTH, ("06f6967d5df6fcf3bcd9003f3e62c0dc7897903cdd82df6b0951c1da4aebb477",)),
}
NOTICE_TEXTS_PLATFORM = {
    ("linux", "Other notices in the SDL 3 sources linked into this binary"):
        ("4fc33cbf8ed8919015a9e35f55b04c4e22361c7d4eb540225e25b5de3307c0c0",),
    ("windows", "Other notices in the SDL 3 sources linked into this binary"):
        ("2ba6cf922d664383c2a00559aaa6fb1752b6f4c425c13327c40b93117b19178b",),
}
# Optional sections are in a program only when it holds this text of the component's own code (tests/test_pc_dist.py proves that each text is
# in the source it stands for); every other section of NOTICE_TEXTS is always needed. The section and the text go together: one
# without the other is refused, so a text that has changed in the source cannot switch the check off.
VULKAN_MARK = b"no usable Vulkan device (%u found"
FSR_MARKS = (b"mml_ffx_vkGetDeviceProcAddr", b"mml_ffx_mz_uncompress")
NOTICES_BY_MARK = {
    "FidelityFX Super Resolution 1 (ported to C), MIT licence": b"Clean edges when the picture is enlarged. Works at once.",
    'Vulkan-Headers (Khronos Group), used under the MIT licence of its "Apache-2.0 OR MIT" choice': VULKAN_MARK,
    "FidelityFX SDK (MIT-listed sources)": FSR_MARKS[0],
    "miniz 3.0.2 (FidelityFX backend)": FSR_MARKS[1],
}
EXECUTABLE = set(RELEASE_EXE.values())
# What keeps game data and stray files out of a member we do ship (m7-distcap20a). Our PE file stores the program's zero-filled arrays,
# which the ELF file only names, so the Windows program has a size cap of its own; what a program holds besides empty blocks has a limit.
MAX_MEMBER = 64 << 20
MAX_WINDOWS_PROGRAM = 128 << 20
FILLED_BLOCK = 4096
MAX_FILLED = 21 << 20          # the largest is the Windows program: 19.58 MiB, 4.58 of them FSR 2.3 and 3.1, nearly all their shaders (MJS 261229-233300-b671b0)
# the sonames the Linux program's SDL3 must be able to load (its `.note.dlopen` lists them), with the build host's development
# package SDL's configure step needs to find each (it drops a missing one silently) and what the player loses without it
REQUIRED_DLOPEN = {
    "libdecor-0.so.0": ("libdecor-0-dev", "GNOME/Wayland shows no title bar"),                       # m7-reldecor1
    "libusb-1.0.so.0": ("libusb-1.0-0-dev", "SDL's HIDAPI drives no USB pad through libusb"),          # m7-rellibusb1
}
DLOPEN_NOTE_TYPE = 0x407C0C0A          # NT_FDO_DLOPEN_METADATA, owner "FDO" (systemd's ELF dlopen metadata spec)

README = """Mega Man Legends PC {version} (Linux x86-64)
=================================================

{warning}Source revision: {revision}.

A native PC port of the US release of Mega Man Legends (NTSC-U, SLUS-00603),
rebuilt from the project's decompiled C.
{controls}

{heading}
{features}

Set the options in the game (Options, L2 and R2 turn the pages) or under
[options] in the settings file, for example controls.scheme=1.0.
./"Mega Man Legends" --list-options shows the settings and their values.{advice}

Beside an installed 1.0
-----------------------
You can keep 1.0 and play either one. Unpack this archive into its own folder.
{migration}

This download contains no game data. You need your own copy of the game: a
disc image of the US release as a CHD, raw BIN/CUE pair or unencrypted single-disc PBP. The game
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
  - your own US disc image (CHD, BIN/CUE or unencrypted single-disc PBP)

First run
---------
  1. Unpack the archive anywhere and run ./"Mega Man Legends" (no arguments).
  2. The launcher opens. Under Disc, choose your CHD, CUE or PBP file. Start becomes
     available when the image is recognised as the US release.
  3. Set display, audio and controls if you like, then select Start. Your
     settings are saved and the game opens. For the game's name and icon in the
     dock and on the desktop, run ./"Mega Man Legends" --install-desktop once.
     It adds a "Mega Man Legends 2.0" shortcut to your desktop folder, beside
     the one of 1.0; if GNOME shows it greyed out, right-click it and choose
     Allow Launching.
  4. At the title press Return (Start). W, A, S and D move, the mouse aims and
     fires, Space is Cross: it confirms and jumps.
     Escape opens the menu. Choose Quit game to exit. F11 toggles fullscreen.

Settings are saved in $XDG_CONFIG_HOME/mml-pc/config-2.0.ini (else
~/.config/mml-pc/config-2.0.ini), memory cards in $XDG_DATA_HOME/mml-pc/
(else ~/.local/share/mml-pc/) as card1-2.0.mcd and card2-2.0.mcd. 1.0 uses
config.ini, card1.mcd and card2.mcd there.

Which build is this?
  ./"Mega Man Legends" --version

To run one session with a given image:
  ./"Mega Man Legends" --play --chd /path/to/your.chd   (or --cue /path/to/your.cue)
  For PBP use --chd /path/to/your.pbp.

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
{warning}Source revision: {revision}
{controls}

{heading}
{features}

Set the options in the game (Options, L2 and R2 turn the pages) or under
[options] in the settings file, for example controls.scheme=1.0.
"Mega Man Legends.exe" --list-options shows the settings and their values.{advice}

Beside an installed 1.0
-----------------------
You can keep 1.0 and play either one. Expand this zip into its own folder.
{migration}

This unofficial fan project contains no game data. Supply your own US
Mega Man Legends (NTSC-U SLUS-00603) disc image, read-only, as CHD, BIN/CUE or unencrypted single-disc PBP.
Windows 10 or newer, x86-64. No separate MinGW runtime installation needed.

Files: "Mega Man Legends.exe", THIRD_PARTY_NOTICES.txt, LICENSE,
README-FIRST.txt.
The project is MIT licensed; linked libraries retain their own terms in
THIRD_PARTY_NOTICES.txt, including SDL3, ImGui, libchdr and MinGW-w64.

First run
---------
1. Expand the zip into a writable folder and open the folder inside it.
2. Put your CHD at disks\\us\\MEGAMAN_LEGENDS.chd beside "Mega Man Legends.exe"
   (create disks and us). For BIN/CUE or PBP, use the launcher's Disc chooser;
   retain every BIN referenced by the CUE beside it.
3. Double-click "Mega Man Legends.exe" (the blue MML icon). Choose your disc
   under Disc, adjust display, audio and controls, then Start. Return is
   Start, W, A, S and D move, the mouse aims and fires, Space is Cross (it
   confirms and jumps); Escape opens the menu and F11 toggles fullscreen.

The default data root is the folder containing the program, independent of
where it is started. Keep that folder writable: build holds output files.
--data-root DIR selects another existing data root with its own disks/us.
With HOME unset, settings and cards use %APPDATA%/mml-pc (config-2.0.ini,
card1-2.0.mcd, card2-2.0.mcd; 1.0 uses config.ini, card1.mcd, card2.mcd).
An absolute HOME uses .config/mml-pc and .local/share/mml-pc under HOME; absolute XDG_CONFIG_HOME / XDG_DATA_HOME
override those roots. Back up your cards.

A check from this folder in PowerShell (no window; exits after two frames):
  & ".\\Mega Man Legends.exe" --play --headless --frames 2 --card1-scratch
For a disc elsewhere add --chd 'C:\\path\\your.chd' (or --cue). For PBP use --chd with the .pbp path. --version alone
prints which build this is.

The source's docs/playing.md covers controls and troubleshooting.
Mega Man Legends is by Capcom; this project is not endorsed by Capcom.
"""


# the README's example of a system with the binary's minimum glibc (user ruling RP-Q1 (a), 2026-12-01: the 1.0 binary is built on
# Ubuntu 26.04 and needs glibc 2.43); a minimum not listed gets no example
GLIBC_EXAMPLES = {"2.43": "Ubuntu 26.04"}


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


def exe_kind(data):
    """'ELF' (x86-64), 'PE' (an MZ image whose e_lfanew points at `PE\\0\\0` with machine x86-64) or None."""
    if data[:4] == b"\x7fELF" and len(data) > 19 and data[4] == 2 and data[18:20] == b"\x3e\x00":
        return "ELF"
    if data[:2] == b"MZ" and len(data) >= 0x40:
        pe = int.from_bytes(data[0x3C:0x40], "little")
        if data[pe:pe + 4] == b"PE\0\0" and data[pe + 4:pe + 6] == b"\x64\x86":
            return "PE"
    return None


def cut_short(data, kind):
    """Why an x86-64 image of `kind` ('ELF' or 'PE') is not whole, or None: its headers to their last byte (an ELF's program and
    section tables, a PE's section table), every section and segment, and a PE's symbol and string tables must lie inside the file. A
    program cut short has a good header, and what is gone cannot be searched. The headers count for themselves (m7-winvk20afix2): the
    last section need not have any bytes in the file."""
    try:
        if kind == "ELF":
            segments, table = struct.unpack_from("<QQ", data, 0x20)
            segsize, nsegments, size, count = struct.unpack_from("<HHHH", data, 0x36)
            if not count or size < 64:
                return "it has no section table"
            if nsegments and segsize < 56:
                return "its program headers cannot be read"
            headers = [struct.unpack_from("<IIQQQQ", data, table + i * size) for i in range(count)]
            loads = [struct.unpack_from("<QQQQ", data, segments + i * segsize + 8) for i in range(nsegments)]
            ends = [table + count * size, *(h[4] + h[5] for h in headers if h[1] != 8),      # 8: SHT_NOBITS, nothing in the file
                    *([segments + nsegments * segsize] if nsegments else []), *(offset + size for offset, _, _, size in loads)]
        else:
            pe = int.from_bytes(data[0x3C:0x40], "little")
            count, _, symbols, nsymbols, optional = struct.unpack_from("<HIIIH", data, pe + 6)
            if not count:
                return "it has no section table"
            headers = [struct.unpack_from("<II", data, pe + 24 + optional + i * 40 + 16) for i in range(count)]
            ends = [pe + 24 + optional + count * 40, *(offset + size for size, offset in headers)]
            if symbols:
                strings = symbols + 18 * nsymbols
                ends.append(strings + max(4, struct.unpack_from("<I", data, strings)[0]))
    except struct.error:
        return "its tables lie outside the file"
    return f"it is {len(data)} bytes long and needs {max(ends)}" if max(ends) > len(data) else None


def filled_bytes(data):
    """The bytes of `data` in blocks of FILLED_BLOCK that are not all zero. Whole blocks, not single bytes: data with many zeros in it
    (a 4-bit picture) counts in full, only empty memory does not."""
    blocks = (data[i:i + FILLED_BLOCK] for i in range(0, len(data), FILLED_BLOCK))
    return sum(len(block) for block in blocks if block.count(0) != len(block))


def check_size(member, size, windows):
    """Refuse an archive member of `size` bytes over its cap; the Windows program is the one with a cap of its own."""
    cap = MAX_WINDOWS_PROGRAM if windows and member.partition("/")[2] == RELEASE_EXE["windows"] else MAX_MEMBER
    if size > cap:
        raise Refusal(f"{member}: over the {cap >> 20} MiB member cap")


def check_exe(path, forbidden=None):
    """`--check-exe` (m7-relpath1fix1; RP-Q2 (b) covers both release binaries): a release executable (build/pc/release/pc_game or the
    Windows build/win/release/pc_game.exe, which `make dist-windows` ships since m7-winproof1) is an x86-64 ELF or PE image holding none of `forbidden` (default
    `build_paths()`), searched as UTF-8 and as UTF-16LE (Windows wide strings). Returns (kind, the paths searched); raises Refusal."""
    forbidden = build_paths() if forbidden is None else forbidden
    data = Path(path).read_bytes()
    kind = exe_kind(data)
    if kind is None:
        raise Refusal(f"{path}: not an x86-64 ELF or PE executable")
    if cut := cut_short(data, kind):
        raise Refusal(f"{path}: the program is cut short: {cut}")
    if not forbidden:
        raise Refusal(f"{path}: no build path to look for")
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
        if any(note[pos:]):
            raise bad("the section ends inside a note")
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
    if r.returncode != 0:                           # an empty answer would read as "no changes" or "no tag"
        raise Refusal(f"git {args[0]} failed: {r.stderr.strip()[-300:]}")
    return r.stdout.strip()


def version_info(explicit, platform=PLATFORM):
    sha = git("rev-parse", "HEAD")
    dirty = bool(git("status", "--porcelain", "--untracked-files=no"))
    tag = git("tag", "--points-at", "HEAD", "--list", f"v*-{platform}")
    warnings = []
    if explicit:
        version = explicit
    elif "\n" in tag:
        raise Refusal(f"HEAD has several v*-{platform} tags ({', '.join(tag.split())}): name one with --version")
    elif tag:
        version = re.sub(rf"^v|-{platform}$", "", tag)
    else:
        version = f"{version20.load(ROOT)[0]}-{sha[:12]}"
        warnings.append(f"HEAD has no v*-{platform} tag: version {version}")
    if dirty:
        version += "-dirty"
        warnings.append("the tracked tree has uncommitted changes")
    if not re.fullmatch(VERSION_RE, version):
        raise Refusal(f"version {version!r}: letters, digits and . _ + - only")
    revision = sha + (" (with uncommitted changes)" if dirty else "")
    return version, revision, warnings


def check_label(game, target, version):
    """Refuse a version that is not config/pc_version.yaml's, or a program built at another commit or with another version."""
    listed, label = version20.load(ROOT)[0], version20.label(ROOT)
    if version.removesuffix("-dirty") not in (listed, f"{listed}-{git('rev-parse', 'HEAD')[:12]}"):
        raise Refusal(f"version {version}: {version20.LIST} says {listed}")
    if label.encode() + b"\0" not in game:
        raise Refusal(f"{target} does not call itself {label}: configure and build it at this commit")
    return label


def game_paths(platform):
    """(the shipped executable, its ninja file): the release programs (RP-Q2 (b)), Linux build/pc/release/pc_game (m7-relpath1),
    Windows build/win/release/pc_game.exe (m7-relpath1fix1; shipped since m7-winproof1)."""
    if platform == "windows":
        return ROOT / "build/win/release/pc_game.exe", ROOT / "build/win/build.ninja"
    return ROOT / "build/pc/release/pc_game", ROOT / "build/pc/build.ninja"


def up_to_date(platform=PLATFORM):
    game, ninja = game_paths(platform)
    target = str(game.relative_to(ROOT))
    if not game.is_file() or not ninja.is_file():
        raise Refusal(f"{target} is missing: run make {'win' if platform == 'windows' else 'pc'} first "
                      f"(make dist-{platform} does)")
    r = run(["ninja", "-f", str(ninja.relative_to(ROOT)), "-n", target])
    if r.returncode != 0 or "no work to do" not in r.stdout:
        raise Refusal(f"{target} is not up to date: rebuild first")


def relink_with_map(work, platform=PLATFORM):
    """Replay the exact link with a map; refuse a binary differing from the shipped one."""
    game, ninja = game_paths(platform)
    target = str(game.relative_to(ROOT))
    r = run(["ninja", "-f", str(ninja.relative_to(ROOT)), "-t", "commands", target])
    if r.returncode != 0 or not r.stdout.strip():
        raise Refusal(f"cannot read {target}'s link command")
    cmd = r.stdout.strip().splitlines()[-1]
    needle = f" -o {target} "
    if needle not in cmd:
        raise Refusal(f"link command has no {needle!r}")
    # PE export directories can include the output basename (the FSR API exports symbols).
    # Keep it identical without ever overwriting the program we are verifying.
    mapf = work / (game.name + ".map")
    with tempfile.TemporaryDirectory(dir=work) as directory:
        out = Path(directory) / game.name
        cmd = cmd.replace(needle, f" -o {shlex.quote(str(out))} -Wl,-Map={shlex.quote(str(mapf))} ", 1)
        r = subprocess.run(["sh", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            raise Refusal("the relink with -Map failed:\n" + r.stderr[-2000:])
        if out.read_bytes() != game.read_bytes():
            raise Refusal(f"the relink with -Map differs from {target}: map does not describe shipped binary")
    return mapf


def min_glibc(path):
    r = run(["objdump", "-T", str(path)])
    vers = {tuple(int(x) for x in v.split(".")) for v in re.findall(r"GLIBC_(\d+(?:\.\d+)+)", r.stdout)}
    if r.returncode != 0 or not vers:
        raise Refusal("cannot read pc_game's glibc symbol versions (objdump -T)")
    return ".".join(map(str, max(vers)))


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
            ti.size, ti.mode, ti.mtime = len(data), 0o755 if name in EXECUTABLE else 0o644, mtime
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
            info.external_attr = (stat.S_IFREG | (0o755 if name in EXECUTABLE else 0o644)) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, files[name], compresslevel=9)


def read_archive(path, windows):
    """[(member, is a folder, is a regular file, mode, bytes)] of a release archive read to its last byte. A cut file, a bad checksum
    and bytes that belong to no member (behind a tar's end, between or around a zip's members) are refused: they would go unseen."""
    try:
        return read_zip(path.read_bytes()) if windows else read_tar(path.read_bytes())
    except (OSError, EOFError, zlib.error, tarfile.TarError, zipfile.BadZipFile, struct.error, RuntimeError, ValueError) as e:
        raise Refusal(f"{path.name}: cannot be read to its end ({type(e).__name__}: {e})")


def read_zip(raw):
    members, end = [], 0
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for info in sorted(z.infolist(), key=lambda info: info.header_offset):
            mode = info.external_attr >> 16
            regular = not info.is_dir() and stat.S_IFMT(mode) in (0, stat.S_IFREG)
            check_size(info.filename, info.file_size, windows=True)
            if info.header_offset != end:
                raise Refusal(f"{info.filename}: bytes of no member before it")
            end += 30 + sum(struct.unpack_from("<HH", raw, end + 26)) + info.compress_size
            members.append((info.filename.rstrip("/"), info.is_dir(), regular, mode & 0o777, z.read(info)))
    magic, count, size, offset, comment = struct.unpack("<4s6xHIIH", raw[-22:])
    if magic != b"PK\5\6" or comment or count != len(members) or offset != end or offset + size != len(raw) - 22:
        raise Refusal("bytes of no member in the zip")
    return members


def read_tar(raw):
    cap = (len(ALLOWED) + 1) * MAX_MEMBER
    with gzip.GzipFile(fileobj=io.BytesIO(raw)) as gz:
        data = gz.read(cap + 1)                     # to the gzip's end, so its checksum and length are checked
    if len(data) > cap:
        raise Refusal(f"the unpacked tar is over {cap >> 20} MiB")
    members, end = [], 0
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as tar:
        for ti in tar:
            check_size(ti.name, ti.size, windows=False)
            members.append((ti.name, ti.isdir(), ti.isreg(), ti.mode, tar.extractfile(ti).read() if ti.isreg() else b""))
            end = ti.offset_data + (-(-ti.size // 512) * 512 if ti.isreg() else 0)
    if len(data) < end + 1024 or any(data[end:]):   # tarfile also stops, without a word, at a header it cannot read
        raise Refusal("the tar does not end after its last readable member")
    return members


# `\Z`: the last section may have no text, and must still be seen as a section
SECTION_RE = re.compile(rf"^{notices.RULE}\n([^\n]+)\nSource: [^\n]+\n{notices.RULE}\n(?:\n|\Z)", re.M)


def notice_problems(platform, program, text):
    """What is wrong with the notices file `text` of `program` (bytes), [] when nothing is: it must be the header and, once each, the
    sections of the components the program holds, each with the whole licence text of NOTICE_TEXTS."""
    head, *parts = SECTION_RE.split(text)
    sections = list(zip(parts[::2], parts[1::2]))
    titles = [title for title, _ in sections]
    want = [title for title, (platforms, _) in NOTICE_TEXTS.items()
            if platform in platforms and (title not in NOTICES_BY_MARK or NOTICES_BY_MARK[title] in program)]
    found = []
    header = re.escape(notices.HEADER.format(platform=platform.capitalize(), comps="@")).replace("@", "[^\n]+")
    if not re.fullmatch(header + r"\n", head):
        found.append("the header is not that of tools/pc/notices.py")
    lost = [title for title in want if title not in titles]
    if lost:
        found.append(f"no notice for {', '.join(lost)}, which the program holds")
    for title in dict.fromkeys(titles):
        if titles.count(title) > 1:
            found.append(f"{title}: twice")
        if title not in NOTICE_TEXTS:
            found.append(f"{title}: no text to compare it with (NOTICE_TEXTS)")
        elif title not in want:
            found.append(f"a notice for {title}, which the program does not seem to hold (NOTICES_BY_MARK)")
    for title, body in sections:
        if title in NOTICE_TEXTS:
            body = body.rstrip("\n")
            digest = hashlib.sha256(body.encode()).hexdigest()
            if not body.strip():
                found.append(f"{title}: no licence text")
            elif digest not in (*NOTICE_TEXTS[title][1], *NOTICE_TEXTS_PLATFORM.get((platform, title), ())):
                found.append(f"{title}: not the licence text of the pinned source (sha256 {digest})")
    return found


def readme_text(platform, version, revision, glibc=""):
    configured, rows = version20.load(ROOT)
    preview = version20.is_preview(configured)
    heading = "New in 2.0 so far" if preview else "New in 2.0"
    return (README_WINDOWS if platform == "windows" else README).format(
        version=version, revision=revision, glibc=glibc, glibc_example=glibc_example(glibc),
        warning="This is a 2.0 test build: unfinished work for trying out, not a release.\n" if preview else "",
        advice='\nOptions marked "Not included in this build" do nothing yet.' if preview else "",
        heading=heading + "\n" + "-" * len(heading),
        controls="""The default is 2.0 (mouse and stick aim).
For 1.0 (original), open Options, then Controls. The change takes effect
when you leave Options. Choose Game settings separately.
In the launcher, Advanced > Renderer selects the SDL driver (default auto).
In the game, Graphics > Renderer changes how the scene is drawn on restart.""",
        migration="""Close 1.0 before importing its settings or cards. If you have no 2.0 settings
yet, 2.0 can copy your 1.0 settings. Each card is copied separately when
first used, so card 2 can be imported later when you enable it. The copies
are independent. Changes in 2.0 leave your 1.0 files alone.""",
        features=version20.feature_text(rows))


def text_problems(platform, version, texts):
    """What is wrong with LICENSE and README-FIRST.txt: each must be ours, whole. The readme is written again for the archive's version
    and compared line by line; only its revision and, on Linux, its glibc version are taken from the text itself. One that cannot be
    read there is a finding of its own: what stands in for it below only serves the message (m7-winvk20afix2)."""
    found = []
    if texts["LICENSE"] != (ROOT / "LICENSE").read_bytes():
        found.append("LICENSE: not the project's LICENSE file")
    text = texts["README-FIRST.txt"].decode("utf-8")
    revision = re.search(r"^Source revision: ([0-9a-f]{40}(?: \(with uncommitted changes\))?)", text, re.M)
    glibc = re.search(r"with glibc (\d+(?:\.\d+)+) or newer", text)
    if not revision:
        found.append("README-FIRST.txt: its source revision cannot be read")
    if platform == "linux" and not glibc:
        found.append("README-FIRST.txt: its glibc version cannot be read")
    lines = text.split("\n")
    want = readme_text(platform, version, revision[1] if revision else "<40 hex digits>", glibc[1] if glibc else "<version>").split("\n")
    if lines != want:
        at = next((i for i, (a, b) in enumerate(zip(lines, want)) if a != b), min(len(lines), len(want)))
        found.append(f"README-FIRST.txt: line {at + 1} is not ours: {(want + ['(no line)'])[min(at, len(want))]!r} belongs there")
    return found


def require_renderer(platform, version, program):
    """A 2.x package has the Vulkan renderer and AMD's kit: without them Options and launcher would only show greyed rows."""
    if version.startswith("2.") and VULKAN_MARK not in program:
        raise Refusal(f"{version}: program lacks the Vulkan renderer. Run make pc-vk-sdk then make dist-{platform}")
    if version.startswith("2.") and (lacks := [mark.decode() for mark in FSR_MARKS if mark not in program]):
        raise Refusal(f"{version}: program lacks FSR 2.3 and 3.1 ({', '.join(lacks)}). Run make pc-fsr-sdk FSR_TARGET={platform} then make dist-{platform}")


def check_archive(path, forbidden=None):
    """The shared allow-list gate for Linux tarballs and Windows zip files; no member holds one of `forbidden` (default
    `build_paths()`; Linux m7-relpath1, Windows m7-winproof1, which also searches UTF-16LE). Returns [(mode, size, sha256, name)];
    raises Refusal on the first problem."""
    windows = path.name.endswith("-windows-x86_64.zip")
    forbidden = build_paths() if forbidden is None else forbidden
    platform, suffix = ("windows", ".zip") if windows else ("linux", ".tar.gz")
    if not forbidden:
        raise Refusal(f"{path.name}: no build path to look for")
    named = re.fullmatch(rf"mml-pc-({VERSION_RE})-{platform}-{ARCH}{re.escape(suffix)}", path.name)
    if not named:
        raise Refusal(f"{path.name}: not a mml-pc-<version>-{platform}-{ARCH}{suffix} name")
    top = path.name[:-len(suffix)]
    executable = RELEASE_EXE[platform]
    allowed = (executable, *ALLOWED[1:])
    rows, seen, texts = [], set(), {}
    members = read_archive(path, windows)
    raw = path.read_bytes()                         # the archive's own fields: a gzip header's file name, pax records, zip extra fields
    if held := embedded_paths(raw + (b"" if windows else gzip.decompress(raw)), forbidden, wide=windows):
        if not any(embedded_paths(data, forbidden, wide=windows) for *_, data in members):       # else the loop names the member
            raise Refusal(f"{path.name}: its own headers hold the build path {held[0]}")
    for member, directory, regular, mode, data in members:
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
        texts[name] = data
        if name == executable:
            if windows:
                pe = int.from_bytes(data[0x3c:0x40], "little")
                if (len(data) < 64 or data[:2] != b"MZ" or pe < 64 or
                        data[pe:pe + 6] != b"PE\0\0\x64\x86" or data[pe + 24:pe + 26] != b"\x0b\x02"):
                    raise Refusal(f"{member}: not an x86-64 PE executable")
            elif len(data) < 20 or data[:5] != b"\x7fELF\x02" or data[18:20] != b"\x3e\x00":
                raise Refusal(f"{member}: not an x86-64 ELF executable")
            if cut := cut_short(data, "PE" if windows else "ELF"):
                raise Refusal(f"{member}: the program is cut short: {cut}")
            if (filled := filled_bytes(data)) > MAX_FILLED:
                raise Refusal(f"{member}: {filled} bytes in blocks that are not empty, over the {MAX_FILLED >> 20} MiB for a program: "
                              "find out what was added before raising MAX_FILLED")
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
    require_renderer(platform, named[1], texts[executable])
    wrong = text_problems(platform, named[1], texts)
    wrong += [f"THIRD_PARTY_NOTICES.txt: {why}" for why in
              notice_problems(platform, texts[executable], texts["THIRD_PARTY_NOTICES.txt"].decode("utf-8"))]
    if wrong:
        raise Refusal(f"{top}: {'; '.join(wrong)}")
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
    ap.add_argument("--version", help="the version in the archive name, that of config/pc_version.yaml (default: the platform tag on HEAD, else "
                    "<version>-<sha>)")
    ap.add_argument("--out", type=Path, default=ROOT / "build/dist", help="output folder (default build/dist)")
    ap.add_argument("--check", type=Path, metavar="ARCHIVE", help="only check an existing archive")
    ap.add_argument("--platform", choices=("linux", "windows"), default="linux")
    ap.add_argument("--check-exe", type=Path, metavar="EXE", help="only the build-path check of one executable (ELF or PE, e.g. "
                    "build/win/release/pc_game.exe)")
    ap.add_argument("--check-whole", type=Path, nargs="+", metavar="EXE", help="only that each executable (ELF or PE) is not cut short")
    a = ap.parse_args(argv)
    try:
        if a.check_whole:
            for path in a.check_whole:
                data = path.read_bytes()
                kind = exe_kind(data)
                if why := cut_short(data, kind) if kind else "not an x86-64 ELF or PE executable":
                    raise Refusal(f"{path}: {why}")
            print(f"dist: whole: {len(a.check_whole)} program(s)")
            return 0
        if a.check_exe:
            kind, paths = check_exe(a.check_exe)
            print(f"dist: path check: {a.check_exe} ({kind}) holds none of {len(paths)} build path(s) (checkout root, home; UTF-8 and UTF-16LE)")
            return 0
        if a.check:
            print_check(a.check)
            return 0
        platform = a.platform
        game_path, _ = game_paths(platform)
        executable = RELEASE_EXE[platform]
        up_to_date(platform)
        if platform == "windows":
            check_link_time(game_path)
            print(f"dist: link time check: {game_path.name} has no PE link time")
        version, revision, warnings = version_info(a.version, platform)
        target = game_path.relative_to(ROOT) if game_path.is_relative_to(ROOT) else game_path
        game = game_path.read_bytes()
        print(f"dist: version check: {target} calls itself {check_label(game, target, version)}")
        require_renderer(platform, version, game)
        work = a.out / ("work-windows" if platform == "windows" else "work")
        work.mkdir(parents=True, exist_ok=True)
        mapf = relink_with_map(work, platform)
        notice = work / "THIRD_PARTY_NOTICES.txt"
        if notices.main(["--map", str(mapf), "--platform", platform, "--out", str(notice)]) != 0:
            raise Refusal("tools/pc/notices.py refused (above)")
        glibc = min_glibc(game_path) if platform == "linux" else ""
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
            "README-FIRST.txt": readme_text(platform, version, revision, glibc).encode(),
        }
        top = f"mml-pc-{version}-{platform}-{ARCH}"
        archive = a.out / (top + (".zip" if platform == "windows" else ".tar.gz"))
        mtime = int(git("log", "-1", "--format=%ct"))
        (build_zip if platform == "windows" else build_archive)(archive, top, files, mtime)
        print(f"dist: wrote {archive.relative_to(ROOT) if archive.resolve().is_relative_to(ROOT) else archive} "
              f"(version {version}, revision {revision}, platform {platform})")
        digest = print_check(archive)
        Path(f"{archive}.sha256").write_text(f"{digest}  {archive.name}\n")
        for w in warnings:
            print(f"dist: warning: {w}")
        return 0
    except (Refusal, version20.VersionError, OSError, tarfile.TarError, zipfile.BadZipFile) as e:
        print(f"dist: REFUSED: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
