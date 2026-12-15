#!/usr/bin/env python3
"""Build and verify the macOS app bundle `Mega Man Legends.app` (issue #14).

    .venv/bin/python tools/pc/macos_app.py [--program PATH | --build-dir DIR] [--out DIR|APP] [--version V]
                                          [--min-system-version V] [--icns-method auto|iconutil|python]
                                          [--no-sign | --sign-identity IDENTITY]
    .venv/bin/python tools/pc/macos_app.py --check APP

The bundle has the standard layout: `Contents/MacOS/pc_game` (a copy of the built program), `Contents/Info.plist`
(CFBundleIdentifier = PC_APP_ID, CFBundleName/CFBundleDisplayName = PC_APP_NAME, executable, version, minimum macOS,
NSHighResolutionCapable, LSApplicationCategoryType public.app-category.games and AppIcon), `Contents/Resources/AppIcon.icns`
and `Contents/PkgInfo`. The icon is drawn by the project's own `pc_desktop_icon_pixels` (src/pc/sdl/app_identity.c via
tools/pc/macos/app_icon.c; no external art): a 1x/2x iconset at 16..1024 pixels, compiled by `iconutil` when available,
else written as a standard ICNS container in pure Python. No game data is copied or generated.

Without --program the tool takes `<build-dir>/release/pc_game` when present (the PC_RELEASE program that holds no checkout
path), else `<build-dir>/pc_game`; the default build dir is `build/pc`. Without --out the bundle is
`build/pc/Mega Man Legends.app`; an --out ending in `.app` is the bundle path itself. Ad-hoc code signing
(`codesign --force --deep --sign -`) and verification run when `codesign` is installed; --no-sign skips both. Developer ID
signing/notarization for distribution is documented in docs/playing-macos.md (no keys or profiles here).

The bundle is for running from Finder: no arguments starts the player mode launcher (src/pc/game/pc_main.c), whose disc
picker saves `~/Library/Application Support/Mega Man Legends PC/config.ini` (issues #10). Nothing here packages release
notices or README files (issue #15) and no release procedure is defined here (issue #16).
"""
import argparse
import os
import plistlib
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP_IDENTITY = ROOT / "src/pc/sdl/app_identity.h"
APP_ICON_C = ROOT / "tools/pc/macos/app_icon.c"
APP_ICON_SOURCE = ROOT / "src/pc/sdl/app_identity.c"

APP_EXECUTABLE = "pc_game"
ICON_NAME = "AppIcon"
ICON_FILE = ICON_NAME + ".icns"
DEFAULT_VERSION = "1.0"
DEFAULT_MIN_SYSTEM_VERSION = "11.0"
APP_CATEGORY = "public.app-category.games"

# iconutil iconset names: (pixels, file name)
ICONSET_FILES = (
    (16, "icon_16x16.png"),
    (32, "icon_16x16@2x.png"),
    (32, "icon_32x32.png"),
    (64, "icon_32x32@2x.png"),
    (128, "icon_128x128.png"),
    (256, "icon_128x128@2x.png"),
    (256, "icon_256x256.png"),
    (512, "icon_256x256@2x.png"),
    (512, "icon_512x512.png"),
    (1024, "icon_512x512@2x.png"),
)
ICON_PIXEL_SIZES = tuple(sorted({size for size, _ in ICONSET_FILES}))

# standard modern ICNS chunk types holding PNG data (including the @2x aliases)
ICNS_TYPES = (
    (b"icp4", 16), (b"icp5", 32), (b"icp6", 64),
    (b"ic07", 128), (b"ic08", 256), (b"ic09", 512), (b"ic10", 1024),
    (b"ic11", 32), (b"ic12", 64), (b"ic13", 256), (b"ic14", 512),
)


# Mach-O headers/architectures for bundle validation (issue #24: universal arm64 + x86_64).
MH_MAGIC_64 = b"\xcf\xfa\xed\xfe"
MH_MAGIC = b"\xce\xfa\xed\xfe"
MH_MAGIC_64_BE = b"\xfe\xed\xfa\xcf"
MH_MAGIC_BE = b"\xfe\xed\xfa\xce"
FAT_MAGIC = 0xCAFEBABE
FAT_CIGAM = 0xBEBAFECA
FAT_MAGIC_64 = 0xCAFEBABF
FAT_CIGAM_64 = 0xBFBAFECA
MH_EXECUTE = 2
CPU_NAMES = {0x0100000C: "arm64", 0x01000007: "x86_64", 0x0000000C: "arm",
             0x00000007: "i386", 0x0200000C: "arm64_32"}


class BuildError(Exception):
    """A setup or bundle-build error (exit status 1)."""


def app_identity(identity_path=APP_IDENTITY):
    """(PC_APP_NAME, PC_APP_ID) from src/pc/sdl/app_identity.h (the one definition)."""
    path = Path(identity_path)
    text = path.read_text()
    name = re.search(r'^#define PC_APP_NAME "([^"]+)"', text, re.M)
    ident = re.search(r'^#define PC_APP_ID "([^"]+)"', text, re.M)
    if not name or not ident:
        raise BuildError(f"no PC_APP_NAME or PC_APP_ID in {path}")
    return name.group(1), ident.group(1)


def app_id(identity_path=APP_IDENTITY):
    """PC_APP_ID from src/pc/sdl/app_identity.h (matches tools/pc/install_desktop.py)."""
    return app_identity(identity_path)[1]


def default_version(root=ROOT):
    """The `v<version>-macos` tag on HEAD when one names it, else the base 1.0 (--version overrides)."""
    try:
        r = subprocess.run(["git", "describe", "--tags", "--exact-match", "--match", "v*-macos", "HEAD"],
                           cwd=root, capture_output=True, text=True)
    except OSError:
        r = None
    if r is not None and r.returncode == 0 and r.stdout.strip():
        return re.sub(r"^v|-macos$", "", r.stdout.strip())
    return DEFAULT_VERSION


def validate_version(version):
    version = str(version).strip()
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]*", version):
        raise BuildError(f"version {version!r}: letters, digits and . _ + - only")
    return version


def validate_min_system_version(version):
    version = str(version).strip()
    if not re.fullmatch(r"\d+(\.\d+){0,2}", version):
        raise BuildError(f"minimum system version {version!r}: expected a macOS version such as 11.0")
    return version


def host_c_compiler(env=None):
    """The host C compiler: $CC, else clang/cc/gcc found on PATH."""
    env = os.environ if env is None else env
    cc = (env.get("CC") or "").strip()
    if cc:
        return shlex.split(cc)
    for candidate in ("clang", "cc", "gcc"):
        path = shutil.which(candidate)
        if path:
            return [path]
    raise BuildError("no host C compiler (set CC or install clang/cc/gcc)")


def find_program(build_dir=None, program=None):
    """The built program: --program, else `<build-dir>/release/pc_game` when it exists, else `<build-dir>/pc_game`."""
    if program is not None:
        path = Path(program)
        if not path.is_file():
            raise BuildError(f"pc_game program not found: {path}")
        return path
    build = ROOT / "build/pc" if build_dir is None else Path(build_dir)
    if not build.is_absolute():
        build = ROOT / build
    for candidate in (build / "release" / APP_EXECUTABLE, build / APP_EXECUTABLE):
        if candidate.is_file():
            return candidate
    raise BuildError(f"no built {APP_EXECUTABLE} under {build} (release/{APP_EXECUTABLE} or {APP_EXECUTABLE}): "
                     "run `make mac` (or `make pc`) first")


def bundle_path(out, name):
    """The .app path: an --out ending in .app is the bundle itself, else DIR/<CFBundleName>.app."""
    out = Path(out)
    return out if out.suffix == ".app" else out / f"{name}.app"


def compile_icon_tool(work, compiler=None):
    """Compile tools/pc/macos/app_icon.c with app_identity.c (no SDL) into work/app_icon."""
    work = Path(work)
    work.mkdir(parents=True, exist_ok=True)
    binary = work / "app_icon"
    cmd = [*(compiler or host_c_compiler()), "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror",
           "-DPC_APP_ICON_PIXELS_ONLY", "-o", str(binary), str(APP_ICON_C), str(APP_ICON_SOURCE)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        raise BuildError("cannot build the icon helper:\n" + r.stderr.strip())
    return binary


def icon_pixels(tool, size, work):
    """Size x size RGBA bytes from pc_desktop_icon_pixels via the compiled helper."""
    out = Path(work) / f"icon-{size}.rgba"
    r = subprocess.run([str(tool), str(size), str(out)], capture_output=True, text=True)
    if r.returncode != 0:
        raise BuildError(f"icon helper failed for {size} px: {r.stderr.strip()}")
    data = out.read_bytes()
    if len(data) != size * size * 4:
        raise BuildError(f"icon helper wrote {len(data)} bytes for {size} px, expected {size * size * 4}")
    return data


def png_rgba(size, rgba):
    """An 8-bit RGBA non-interlaced PNG of size x size from rows of RGBA bytes."""
    stride = size * 4
    raw = bytearray()
    for y in range(size):
        raw.append(0)  # filter type None
        raw.extend(rgba[y * stride:(y + 1) * stride])

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
            + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def generate_icon_pngs(work, compiler=None):
    """{size: PNG bytes} at every iconset pixel size, drawn by the project's desktop icon generator."""
    work = Path(work)
    tool = compile_icon_tool(work, compiler)
    return {size: png_rgba(size, icon_pixels(tool, size, work)) for size in ICON_PIXEL_SIZES}


def write_iconset(directory, pngs):
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    for size, filename in ICONSET_FILES:
        (directory / filename).write_bytes(pngs[size])
    return directory


def icns_chunks(data):
    """[(type bytes, payload bytes)] from an ICNS container; raises BuildError when malformed."""
    if len(data) < 8 or data[:4] != b"icns":
        raise BuildError("not an ICNS file (bad magic)")
    total = struct.unpack_from(">I", data, 4)[0]
    if total != len(data):
        raise BuildError(f"ICNS length field {total} != file size {len(data)}")
    chunks = []
    pos = 8
    while pos < len(data):
        if pos + 8 > len(data):
            raise BuildError("truncated ICNS chunk header")
        kind = data[pos:pos + 4]
        length = struct.unpack_from(">I", data, pos + 4)[0]
        if length < 8 or pos + length > len(data):
            raise BuildError(f"bad ICNS chunk {kind!r} length {length}")
        chunks.append((kind, data[pos + 8:pos + length]))
        pos += length
    if not chunks:
        raise BuildError("ICNS file has no icon chunks")
    return chunks


def write_icns_python(pngs, path):
    """Write a standard PNG-based ICNS container in pure Python (the fallback when iconutil is unavailable)."""
    payloads = []
    for kind, size in ICNS_TYPES:
        if size not in pngs:
            raise BuildError(f"missing {size} px PNG for ICNS type {kind.decode('ascii')}")
        payloads.append((kind, pngs[size]))
    total = 8 + sum(8 + len(data) for _, data in payloads)
    out = bytearray(b"icns" + struct.pack(">I", total))
    for kind, data in payloads:
        out.extend(kind + struct.pack(">I", 8 + len(data)) + data)
    path = Path(path)
    path.write_bytes(bytes(out))
    icns_chunks(out)
    return path


def write_icns(iconset, pngs, path, method="auto"):
    """Write path from the iconset PNGs: iconutil when available (method auto/iconutil), else pure Python."""
    iconset = Path(iconset)
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    tool = shutil.which("iconutil") if method in ("auto", "iconutil") else None
    if tool:
        r = subprocess.run([tool, "-c", "icns", str(iconset), "-o", str(path)],
                           capture_output=True, text=True)
        if r.returncode == 0 and path.is_file() and path.stat().st_size > 8:
            icns_chunks(path.read_bytes())
            return path
        if method == "iconutil":
            raise BuildError(f"iconutil failed: {r.stderr.strip() or r.stdout.strip()}")
        # iconutil was present but failed: fall through to the pure-Python writer
    elif method == "iconutil":
        raise BuildError("iconutil not found (use --icns-method python)")
    return write_icns_python(pngs, path)


def make_info_plist(name, ident, version, min_system_version):
    """The Info.plist dictionary for the bundle."""
    return {
        "CFBundleDevelopmentRegion": "en",
        "CFBundleDisplayName": name,
        "CFBundleExecutable": APP_EXECUTABLE,
        "CFBundleIconFile": ICON_NAME,
        "CFBundleIdentifier": ident,
        "CFBundleInfoDictionaryVersion": "6.0",
        "CFBundleName": name,
        "CFBundlePackageType": "APPL",
        "CFBundleShortVersionString": version,
        "CFBundleSignature": "????",
        "CFBundleSupportedPlatforms": ["MacOSX"],
        "CFBundleVersion": version,
        "LSApplicationCategoryType": APP_CATEGORY,
        "LSMinimumSystemVersion": min_system_version,
        "NSHighResolutionCapable": True,
        "NSHumanReadableCopyright": "Unofficial fan project. Mega Man Legends is by Capcom.",
        "NSPrincipalClass": "NSApplication",
    }


def _thin_macho(data, label):
    if len(data) < 28:
        raise BuildError(f"{label}: truncated Mach-O header")
    magic = data[:4]
    if magic == MH_MAGIC_64:
        endian, hdr = "<", 32
    elif magic == MH_MAGIC:
        endian, hdr = "<", 28
    elif magic == MH_MAGIC_64_BE:
        endian, hdr = ">", 32
    elif magic == MH_MAGIC_BE:
        endian, hdr = ">", 28
    else:
        raise BuildError(f"{label}: not a Mach-O executable")
    cpu, _sub, filetype, _ncmds, sizeofcmds = struct.unpack_from(endian + "IIIII", data, 4)
    if hdr + sizeofcmds > len(data):
        raise BuildError(f"{label}: Mach-O load commands extend past the end of the file")
    if filetype != MH_EXECUTE:
        raise BuildError(f"{label}: Mach-O filetype {filetype} is not an executable")
    return CPU_NAMES.get(cpu, f"cpu-0x{cpu:x}")


def macho_archs(data, label="<executable>"):
    """Architecture names of a thin or universal Mach-O executable."""
    if len(data) < 4:
        raise BuildError(f"{label}: not a Mach-O executable")
    be = struct.unpack_from(">I", data, 0)[0]
    if be in (FAT_MAGIC, FAT_CIGAM, FAT_MAGIC_64, FAT_CIGAM_64):
        endian = ">" if be in (FAT_MAGIC, FAT_MAGIC_64) else "<"
        is64 = be in (FAT_MAGIC_64, FAT_CIGAM_64)
        if len(data) < 8:
            raise BuildError(f"{label}: truncated fat Mach-O header")
        nfat = struct.unpack_from(endian + "I", data, 4)[0]
        if nfat == 0:
            raise BuildError(f"{label}: fat Mach-O has no slices")
        arch_size = 32 if is64 else 20
        if 8 + nfat * arch_size > len(data):
            raise BuildError(f"{label}: truncated fat Mach-O header")
        archs = []
        for i in range(nfat):
            off = 8 + i * arch_size
            if is64:
                cpu, _sub, offset, size, _align, _res = struct.unpack_from(endian + "IIQQII", data, off)
            else:
                cpu, _sub, offset, size, _align = struct.unpack_from(endian + "IIIII", data, off)
            if size == 0 or offset + size > len(data):
                raise BuildError(f"{label}: fat Mach-O slice {i} lies outside the file")
            arch = _thin_macho(data[offset:offset + size], f"{label} slice {i}")
            archs.append(arch)
        return archs
    return [_thin_macho(data, label)]


def check_macho_arch(data, label, expected):
    """Require a Mach-O executable matching `expected`: arm64 accepts an arm64 or universal image, x86_64 an x86_64 or
    universal image, universal requires both arm64 and x86_64. Foreign architectures are refused."""
    archs = macho_archs(data, label)
    foreign = [a for a in archs if a not in ("arm64", "x86_64")]
    if foreign:
        raise BuildError(f"{label}: foreign Mach-O architecture {foreign[0]}")
    if expected == "universal":
        if not {"arm64", "x86_64"} <= set(archs):
            raise BuildError(f"{label}: not a universal arm64/x86_64 Mach-O executable (has {', '.join(archs)})")
    elif expected == "arm64":
        if "arm64" not in archs:
            raise BuildError(f"{label}: not an arm64 Mach-O executable (has {', '.join(archs)})")
    elif expected == "x86_64":
        if "x86_64" not in archs:
            raise BuildError(f"{label}: not an x86_64 Mach-O executable (has {', '.join(archs)})")
    else:
        raise BuildError(f"{label}: unknown architecture requirement {expected!r}")
    return archs


def verify_bundle(bundle):
    """Check the bundle layout and plist (raises BuildError); returns the parsed plist."""
    bundle = Path(bundle)
    if not bundle.is_dir() or bundle.suffix != ".app":
        raise BuildError(f"{bundle}: not an .app bundle folder")
    contents = bundle / "Contents"
    plist_path = contents / "Info.plist"
    if not plist_path.is_file():
        raise BuildError(f"{plist_path}: missing Info.plist")
    try:
        info = plistlib.loads(plist_path.read_bytes())
    except Exception as e:
        raise BuildError(f"{plist_path}: cannot parse: {e}")
    exe = info.get("CFBundleExecutable")
    if not isinstance(exe, str) or not exe:
        raise BuildError(f"{plist_path}: CFBundleExecutable missing")
    program = contents / "MacOS" / exe
    if not program.is_file() or not os.access(program, os.X_OK):
        raise BuildError(f"{program}: missing or not executable")
    icon = contents / "Resources" / ICON_FILE
    if not icon.is_file():
        raise BuildError(f"{icon}: missing")
    chunks = icns_chunks(icon.read_bytes())
    kinds = {kind for kind, _ in chunks}
    if not kinds & {b"icp4", b"icp5", b"ic07"}:
        raise BuildError(f"{icon}: has no standard PNG icon chunks")
    if shutil.which("plutil"):
        r = subprocess.run(["plutil", "-lint", str(plist_path)], capture_output=True, text=True)
        if r.returncode != 0:
            raise BuildError(f"plutil -lint failed: {r.stderr.strip() or r.stdout.strip()}")
    if shutil.which("codesign") and (contents / "_CodeSignature").is_dir():
        r = subprocess.run(["codesign", "--verify", "--deep", "--strict", str(bundle)], capture_output=True, text=True)
        if r.returncode != 0:
            raise BuildError(f"codesign --verify failed: {r.stderr.strip() or r.stdout.strip()}")
    return info


def sign_bundle(bundle, identity="-"):
    """Ad-hoc (or the given identity's) codesign and verification; skipped when codesign is absent."""
    tool = shutil.which("codesign")
    if not tool:
        return False
    cmd = [tool, "--force", "--deep", "--sign", identity]
    if identity != "-":
        cmd += ["--options", "runtime", "--timestamp"]
    cmd.append(str(bundle))
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise BuildError(f"codesign failed: {r.stderr.strip() or r.stdout.strip()}")
    r = subprocess.run([tool, "--verify", "--deep", "--strict", "--verbose=2", str(bundle)],
                       capture_output=True, text=True)
    if r.returncode != 0:
        raise BuildError(f"codesign --verify failed: {r.stderr.strip() or r.stdout.strip()}")
    return True


def build_bundle(program, out, version=None, min_system_version=DEFAULT_MIN_SYSTEM_VERSION,
                 icns_method="auto", sign=True, sign_identity="-", compiler=None, quiet=False, required_arch=None):
    """Build (or replace) the .app bundle for program under out; returns the bundle path. `required_arch`
    (`arm64`, `x86_64` or `universal`; None = no check) validates the copied Mach-O executable before signing, so a
    universal app is lipo'd before its ad-hoc signature is applied."""
    name, ident = app_identity()
    program = Path(program)
    if not program.is_file():
        raise BuildError(f"pc_game program not found: {program}")
    version = validate_version(version if version is not None else default_version())
    min_system_version = validate_min_system_version(min_system_version)
    archs = None
    if required_arch is not None:
        archs = check_macho_arch(program.read_bytes(), str(program), required_arch)
    bundle = bundle_path(out, name)
    if bundle.is_symlink() or (bundle.exists() and not bundle.is_dir()):
        raise BuildError(f"{bundle}: exists and is not a plain folder")
    if bundle.exists():
        shutil.rmtree(bundle)
    contents = bundle / "Contents"
    macos = contents / "MacOS"
    resources = contents / "Resources"
    macos.mkdir(parents=True)
    resources.mkdir(parents=True)
    executable = macos / APP_EXECUTABLE
    shutil.copyfile(program, executable)
    os.chmod(executable, 0o755)
    with tempfile.TemporaryDirectory(prefix="mml-macos-app-") as tmp:
        work = Path(tmp)
        pngs = generate_icon_pngs(work, compiler)
        iconset = write_iconset(work / f"{ICON_NAME}.iconset", pngs)
        icns = write_icns(iconset, pngs, work / ICON_FILE, method=icns_method)
        shutil.copyfile(icns, resources / ICON_FILE)
    info = make_info_plist(name, ident, version, min_system_version)
    (contents / "Info.plist").write_bytes(
        plistlib.dumps(info, fmt=plistlib.FMT_XML, sort_keys=True) + b"\n")
    (contents / "PkgInfo").write_bytes(b"APPL????")
    verify_bundle(bundle)
    signed = False
    if sign:
        signed = sign_bundle(bundle, sign_identity)
        if sign and not signed and not quiet:
            print("macos_app: codesign not found: skipped code signing", file=sys.stderr)
    if not quiet:
        listed = sorted(p.relative_to(bundle).as_posix() for p in bundle.rglob("*") if not p.is_dir())
        print(f"macos_app: wrote {bundle} ({', '.join(listed)})")
        print(f"macos_app: executable {program} -> Contents/MacOS/{APP_EXECUTABLE}; "
              f"version {version}, minimum macOS {min_system_version}, id {ident}"
              + (f", arch {required_arch} ({'/'.join(sorted(archs))})" if required_arch is not None else ""))
        if signed:
            print(f"macos_app: code signed ({'ad-hoc' if sign_identity == '-' else sign_identity}) and verified")
    return bundle


def main(argv=None, environ=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--program", type=Path, help="built pc_game (default: build-dir release/pc_game, else pc_game)")
    ap.add_argument("--build-dir", type=Path, default=None, help="PC build directory (default build/pc)")
    ap.add_argument("--out", type=Path, default=ROOT / "build/pc",
                    help="output folder for Mega Man Legends.app, or an explicit .app path (default build/pc)")
    ap.add_argument("--version", default=None, help=f"bundle version (default: v*-macos tag, else {DEFAULT_VERSION})")
    ap.add_argument("--min-system-version", default=DEFAULT_MIN_SYSTEM_VERSION,
                    help=f"LSMinimumSystemVersion (default {DEFAULT_MIN_SYSTEM_VERSION})")
    ap.add_argument("--icns-method", choices=("auto", "iconutil", "python"), default="auto",
                    help="ICNS writer: iconutil when present/auto, or pure Python (default auto)")
    ap.add_argument("--sign-identity", default="-", help="codesign identity (default - ad-hoc)")
    ap.add_argument("--no-sign", action="store_true", help="skip codesign and its verification")
    ap.add_argument("--arch", choices=("arm64", "x86_64", "universal"), default=None,
                    help="require the bundle executable to have this architecture (universal = arm64 + x86_64)")
    ap.add_argument("--check", type=Path, metavar="APP", help="verify an existing bundle and exit")
    args = ap.parse_args(argv)
    try:
        if args.check:
            info = verify_bundle(args.check)
            archs = None
            if args.arch:
                exe = args.check / "Contents" / "MacOS" / str(info.get("CFBundleExecutable", APP_EXECUTABLE))
                archs = check_macho_arch(exe.read_bytes(), str(exe), args.arch)
            print(f"macos_app: OK {args.check} ({info.get('CFBundleIdentifier')}, {info.get('CFBundleShortVersionString')})"
                  + (f" arch {'/'.join(archs)}" if archs else ""))
            return 0
        program = find_program(args.build_dir, args.program)
        build_bundle(program, args.out, version=args.version, min_system_version=args.min_system_version,
                     icns_method=args.icns_method, sign=not args.no_sign, sign_identity=args.sign_identity,
                     required_arch=args.arch)
        return 0
    except BuildError as e:
        print(f"macos_app: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
