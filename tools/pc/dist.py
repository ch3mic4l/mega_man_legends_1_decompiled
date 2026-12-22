#!/usr/bin/env python3
"""Build Linux tar.gz and Windows zip releases (`make dist-linux` / `make dist-windows`; docs/release-audit-1.0.md, "Release procedure").

    .venv/bin/python tools/pc/dist.py [--platform linux|windows] [--version V] [--out DIR]     # after `make pc`
    .venv/bin/python tools/pc/dist.py --check ARCHIVE                # only the allow-list check of an archive
    .venv/bin/python tools/pc/dist.py --check-exe EXE                # only the build-path check of one executable (ELF or PE)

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
regular files, x86-64 ELF or PE executable, UTF-8 text, no PlayStation/disc headers and the 64 MiB member cap; the notices file has
a section for every component linked into that program (`missing_notices`: FSR 1 and the Vulkan headers when it holds them); no member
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
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import notices  # noqa: E402
import version20  # noqa: E402

PLATFORM = "linux"
ARCH = "x86_64"
# the program's name in the archives (user 2026-12-04, m7-rel10name1); the build outputs keep pc_game / pc_game.exe
RELEASE_NAME = "Mega Man Legends"
RELEASE_EXE = {"linux": RELEASE_NAME, "windows": RELEASE_NAME + ".exe"}
ALLOWED = (RELEASE_NAME, "THIRD_PARTY_NOTICES.txt", "LICENSE", "README-FIRST.txt")

# The notices an archive must hold (m7-winvk20a). A section is known by its title line in tools/pc/notices.py (up to a version or
# licence choice), followed by its `Source:` line. ALWAYS: in every program we ship. BY_MARK: when the program holds that text of
# the component's own code (tests/test_pc_dist.py proves that each text is in the source it stands for and reaches a build).
NOTICES_ALWAYS = ("SDL 3 (Simple DirectMedia Layer)", "HIDAPI (in SDL 3)", "libchdr", "LZMA SDK", "miniz", "Zstandard", "Dear ImGui",
                  "GCC runtime libraries")
NOTICES_PLATFORM = {"linux": ("GNU C Library",), "windows": ("MinGW-w64 runtime",)}
NOTICES_BY_MARK = (
    ("FidelityFX Super Resolution 1", b"Enlarges the picture with smooth, sharpened edges instead of the Filter."),
    ("Vulkan-Headers", b"no usable Vulkan device (%u found"),
)
EXECUTABLE = set(RELEASE_EXE.values())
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

This is a 2.0 test build: unfinished work for trying out, not a release.
Source revision: {revision}.

A native PC port of the US release of Mega Man Legends (NTSC-U, SLUS-00603),
rebuilt from the project's decompiled C. With no option turned on
it plays as 1.0 does.

New in 2.0 so far
-----------------
{features}

Options go under [options] in the settings file, for example
game.fast_loading=on. ./"Mega Man Legends" --list-options prints them all; the
ones "Not included in this build" do nothing yet.

Beside an installed 1.0
-----------------------
You can keep 1.0 and play either one. Unpack this archive into its own folder.
2.0 only reads the settings and the memory cards of 1.0, once, on its first
start, and writes files of its own. What you save or change in one afterwards
does not show up in the other. Close 1.0 before the first start of 2.0.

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
     dock and on the desktop, run ./"Mega Man Legends" --install-desktop once.
     It adds a "Mega Man Legends 2.0" shortcut to your desktop folder, beside
     the one of 1.0; if GNOME shows it greyed out, right-click it and choose
     Allow Launching.
  4. At the title press Return (Start); the arrow keys move, Z is Cross.
     Escape or closing the window quits, F11 toggles fullscreen.

Settings are saved in $XDG_CONFIG_HOME/mml-pc/config-2.0.ini (else
~/.config/mml-pc/config-2.0.ini), memory cards in $XDG_DATA_HOME/mml-pc/
(else ~/.local/share/mml-pc/) as card1-2.0.mcd and card2-2.0.mcd. 1.0 uses
config.ini, card1.mcd and card2.mcd there.

Which build is this?
  ./"Mega Man Legends" --version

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
This is a 2.0 test build: unfinished work for trying out, not a release.
Source revision: {revision}
With no option turned on it plays as 1.0 does.

New in 2.0 so far
-----------------
{features}

Options go under [options] in the settings file, for example
game.fast_loading=on. "Mega Man Legends.exe" --list-options prints them all;
the ones "Not included in this build" do nothing yet.

Beside an installed 1.0
-----------------------
You can keep 1.0 and play either one. Expand this zip into its own folder.
2.0 only reads the settings and the memory cards of 1.0, once, on its first
start, and writes files of its own. What you save or change in one afterwards
does not show up in the other. Close 1.0 before the first start of 2.0.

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
With HOME unset, settings and cards use %APPDATA%/mml-pc (config-2.0.ini,
card1-2.0.mcd, card2-2.0.mcd; 1.0 uses config.ini, card1.mcd, card2.mcd).
An absolute HOME uses .config/mml-pc and .local/share/mml-pc under HOME; absolute XDG_CONFIG_HOME / XDG_DATA_HOME
override those roots. Back up your cards.

A check from this folder in PowerShell (no window; exits after two frames):
  & ".\\Mega Man Legends.exe" --play --headless --frames 2 --card1-scratch
For a disc elsewhere add --chd 'C:\\path\\your.chd' (or --cue). --version alone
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


def check_exe(path, forbidden=None):
    """`--check-exe` (m7-relpath1fix1; RP-Q2 (b) covers both release binaries): a release executable (build/pc/release/pc_game or the
    Windows build/win/release/pc_game.exe, which `make dist-windows` ships since m7-winproof1) is an x86-64 ELF or PE image holding none of `forbidden` (default
    `build_paths()`), searched as UTF-8 and as UTF-16LE (Windows wide strings). Returns (kind, the paths searched); raises Refusal."""
    forbidden = build_paths() if forbidden is None else forbidden
    data = Path(path).read_bytes()
    kind = exe_kind(data)
    if kind is None:
        raise Refusal(f"{path}: not an x86-64 ELF or PE executable")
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
        version = f"{version20.load(ROOT)[0]}-{sha[:12]}"
        warnings.append(f"HEAD has no v*-{platform} tag: version {version}")
    if dirty:
        version += "-dirty"
        warnings.append("the tracked tree has uncommitted changes")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]*", version):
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
    out, mapf = work / (game.name + ".relink"), work / (game.name + ".map")
    cmd = cmd.replace(needle, f" -o {shlex.quote(str(out))} -Wl,-Map={shlex.quote(str(mapf))} ", 1)
    r = subprocess.run(["sh", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        raise Refusal("the relink with -Map failed:\n" + r.stderr[-2000:])
    if out.read_bytes() != game.read_bytes():
        raise Refusal(f"the relink with -Map differs from {target}: map does not describe shipped binary")
    out.unlink()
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


def archive_members(path, windows):
    if windows:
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


def missing_notices(platform, program, text):
    """The components linked into `program` (bytes) whose notice section is not in the notices file `text`, by title."""
    lines = text.splitlines()
    titles = [a for a, b in zip(lines, lines[1:]) if b.startswith("Source: ")]
    need = [*NOTICES_ALWAYS, *NOTICES_PLATFORM[platform], *(title for title, mark in NOTICES_BY_MARK if mark in program)]
    return [title for title in need if not any(re.match(re.escape(title) + r"(?![A-Za-z0-9])", line) for line in titles)]


def check_archive(path, forbidden=None):
    """The shared allow-list gate for Linux tarballs and Windows zip files; no member holds one of `forbidden` (default
    `build_paths()`; Linux m7-relpath1, Windows m7-winproof1, which also searches UTF-16LE). Returns [(mode, size, sha256, name)];
    raises Refusal on the first problem."""
    windows = path.name.endswith("-windows-x86_64.zip")
    forbidden = build_paths() if forbidden is None else forbidden
    platform, suffix = ("windows", ".zip") if windows else ("linux", ".tar.gz")
    if not re.fullmatch(rf"mml-pc-(.+)-{platform}-{ARCH}{re.escape(suffix)}", path.name):
        raise Refusal(f"{path.name}: not a mml-pc-<version>-{platform}-{ARCH}{suffix} name")
    top = path.name[:-len(suffix)]
    executable = RELEASE_EXE[platform]
    allowed = (executable, *ALLOWED[1:])
    rows, seen, texts = [], set(), {}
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
        texts[name] = data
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
    lost = missing_notices(platform, texts[executable], texts["THIRD_PARTY_NOTICES.txt"].decode("utf-8"))
    if lost:
        raise Refusal(f"{top}/THIRD_PARTY_NOTICES.txt: no notice for {', '.join(lost)}, which the program holds")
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
    a = ap.parse_args(argv)
    try:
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
        print(f"dist: version check: {target} calls itself {check_label(game_path.read_bytes(), target, version)}")
        work = a.out / ("work-windows" if platform == "windows" else "work")
        work.mkdir(parents=True, exist_ok=True)
        mapf = relink_with_map(work, platform)
        notice = work / "THIRD_PARTY_NOTICES.txt"
        if notices.main(["--map", str(mapf), "--platform", platform, "--out", str(notice)]) != 0:
            raise Refusal("tools/pc/notices.py refused (above)")
        glibc = min_glibc(game_path) if platform == "linux" else ""
        game = game_path.read_bytes()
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
                version=version, revision=revision, glibc=glibc, glibc_example=glibc_example(glibc),
                features=version20.feature_text(version20.load(ROOT)[1])).encode(),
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
    except (Refusal, version20.VersionError, OSError, tarfile.TarError, zipfile.BadZipFile) as e:
        print(f"dist: REFUSED: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
