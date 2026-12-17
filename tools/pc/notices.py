#!/usr/bin/env python3
"""Generate THIRD_PARTY_NOTICES.txt for a release binary of the PC port (m7-relpack1; docs/release-audit-1.0.md).

    .venv/bin/python tools/pc/notices.py --map LINK.map [--platform linux|windows|macos] [--out FILE]
                                         [--sdl-build DIR] [--mingw PREFIX] [--list]

The notice set follows the exact static link: `--map` is GNU ld's `-Map` output on Linux/Windows (tools/pc/dist.py
relinks `pc_game` with `-Wl,-Map` and checks the result is byte-identical to the shipped one), and Apple ld's `-map` output
on macOS (`-Wl,-map,FILE`, a Mach-O link map with an `# Object files:` section; `--platform macos`). Every archive the map
says contributed a member must belong to a known component, or the run fails (exit 1) naming it: a new library cannot reach
a release binary without its notice. On macOS the map's Apple system stubs (`*.tbd`, system `*.dylib` and framework
libraries) are classified as Apple system libraries, which macOS provides and this download does not contain: the build has
no glibc, GCC runtime or MinGW-w64 runtime there. Each notice is cut from the pinned sources' own licence files or
licence comments by marker (a marker that is no longer found is an error too, so the text cannot drift silently):

- the SDL3 tarball (`bin/sdl3-src`, tools/tools.lock): `LICENSE.txt`; HIDAPI under the BSD option it offers
  (`src/hidapi/LICENSE-bsd.txt`); yuv2rgb's `LICENSE`; stb_image's MIT alternative; and every other comment block with a
  copyright line other than SDL's own in the source files of the SDL archive members the map lists (and the project
  headers they include, two levels), the generated Wayland protocol code among them;
- libchdr (`tools/libchdr`): `LICENSE.txt`, LZMA SDK `LICENSE`, miniz's licence comments, dr_flac's licence choice, and
  Zstandard's BSD `LICENSE` (the vendored amalgamation lacks it: the pinned download `bin/zstd-license`, tools/tools.lock);
- Dear ImGui (`tools/imgui`): `LICENSE.txt`, the MIT alternatives of imstb_rectpack/imstb_textedit/imstb_truetype, and the
  embedded ProggyClean / ProggyForever fonts' copyright lines with the MIT permission text;
- the toolchain runtime linked statically: the GCC Runtime Library Exception (libstdc++, libgcc) from the compiler's Debian
  copyright file; on Linux the glibc link exception of the start files and `libc_nonshared.a` (glibc itself stays a system
  shared library); on Windows (`--platform windows`, for m7-winpack1) the MinGW-w64 runtime's copyright file (CRT,
  winpthreads, import libraries) from the `--mingw` prefix (default `$MML_MINGW` or `bin/mingw-w64`).

No path in the notice names the build host (m7-winnotice1): a repo file is shown relative to the repo, a MinGW-w64
file as `<MinGW-w64 prefix>/...`, a system file as `<system>/...`; a home folder, the repo, SDL build or MinGW-w64 path
anywhere in the text, or an absolute path in a line the generator writes, is a refusal.

`--list` prints the components found in the map and the member counts instead of writing. Exit 0 written, 1 a refusal
(unknown archive, missing licence file or marker), 2 usage.
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SDL_SRC = ROOT / "bin/sdl3-src"
ZSTD_LICENSE = ROOT / "bin/zstd-license"
APACHE_LICENSE = ROOT / "bin/apache-2.0-license"
LIBC_COPYRIGHT = Path("/usr/share/doc/libc6/copyright")
CHDR = ROOT / "tools/libchdr"
IMGUI = ROOT / "tools/imgui"
RULE = "=" * 78


class Refusal(Exception):
    pass


# --- the link -----------------------------------------------------------------------------------------------------

def archive_members(map_text):
    """{archive path: set(member)} from the map's "Archive member included" section."""
    if "Archive member included" not in map_text:
        raise Refusal("the map has no 'Archive member included' section (not a GNU ld -Map file?)")
    sec = map_text.split("Archive member included", 1)[1]
    for end in ("Discarded input sections", "Allocating common symbols", "Memory Configuration"):
        sec = sec.split(end, 1)[0]
    out = {}
    for m in re.finditer(r"^(\S+\.a)\(([^)]+)\)", sec, re.M):
        out.setdefault(m.group(1), set()).add(m.group(2))
    return out


MACHO_OBJECTS = "# Object files:"


def macho_link_entries(map_text):
    """(archives, system libraries) from Apple ld's Mach-O `-map` output.

    `archives` is {archive path: set(member)} from the `path/libfoo.a(member.o)` lines of the `# Object files:` section.
    `system` is the sorted list of Apple system stubs and libraries (`*.tbd`, system `*.dylib`, framework libraries) the
    map lists. Object files (`.o`/`.obj`), which are the project's own objects, are checked as present but not returned.
    Raises Refusal on a map without the section, or on a non-object/non-system entry the generator cannot account for."""
    if MACHO_OBJECTS not in map_text:
        raise Refusal("the map has no '# Object files:' section (not a Mach-O ld -map file?)")
    sec = map_text.split(MACHO_OBJECTS, 1)[1]
    archives, system, objects = {}, [], []
    for line in sec.splitlines():
        if line.startswith("# "):               # the next section, e.g. "# Sections:"
            break
        m = re.match(r"^\s*\[\s*\d+\]\s+(.*?)\s*$", line)
        if not m:
            continue
        entry = m.group(1)
        if entry == "linker synthesized":
            continue
        am = re.match(r"^(.*\.a)\(([^()]*)\)$", entry)
        if am:
            archives.setdefault(am.group(1), set()).add(am.group(2))
        elif entry.endswith((".o", ".obj")):
            objects.append(entry)
        elif entry.endswith((".tbd", ".dylib")) or ".framework/" in entry:
            system.append(entry)
        else:
            raise Refusal(f"unrecognized entry in the Mach-O link map: {entry}")
    if not (archives or system or objects):
        raise Refusal("the Mach-O link map lists no object files")
    return archives, sorted(set(system))


def macho_archive_members(map_text):
    """{archive path: set(member)} from a Mach-O ld `-map` file (`--platform macos`)."""
    return macho_link_entries(map_text)[0]


# (component, regex on the archive's path); first match wins
ARCHIVES = [
    ("project", r"(^|/)build/(?:[^/]+/)*lib(pcsdl|pcrt|game|pcovl|pcstubs)\.a$"),
    ("imgui", r"(^|/)libimgui\.a$"),
    ("sdl3", r"(^|/)libSDL3(-static)?\.a$"),
    ("libchdr", r"(^|/)libchdr-static\.a$"),
    ("lzma", r"(^|/)libchdr-lzma\.a$"),
    ("miniz", r"(^|/)libminiz\.a$"),
    ("zstd", r"(^|/)libzstd\.a$"),
    ("gccrt", r"(^|/)lib(stdc\+\+|supc\+\+|gcc|gcc_eh|gcc_s|atomic|quadmath|ssp|ssp_nonshared)\.a$"),
    ("glibc", r"^/usr/lib/[^/]*-linux-gnu/lib(c_nonshared|pthread|dl|rt|m)\.a$"),
]
MINGW_RE = r"(^|/)x86_64-w64-mingw32/lib/lib[^/]+\.a$"
APPLE_SYSTEM_RE = re.compile(
    r"^(?:/usr/lib/|/System/Library/|/Library/Developer/|/Library/Apple/|/Applications/Xcode[^/]*/|"
    r"/Applications/CommandLineTools/)"
    r"(?:.*\.(?:tbd|dylib)$|.*\.framework/.*$|.*/usr/lib/clang/[^/]+/lib/darwin/libclang_rt[^/]*\.a$)|"
    r"(?:^|/)(?:MacOSX[^/]*\.sdk|Platforms/MacOSX\.platform)/.*\.(?:tbd|dylib)$")


def is_apple_system_lib(path):
    """True for an Apple system library/stub (not a library from Homebrew or the checkout)."""
    return bool(APPLE_SYSTEM_RE.search(path))


def classify(archives, platform, system=()):
    comps, unknown = {}, []
    for path, members in sorted(archives.items()):
        comp = next((c for c, rx in ARCHIVES if re.search(rx, path)), None)
        if comp == "glibc" and platform != "linux":
            comp = None
        if comp == "gccrt" and platform == "macos":
            comp = None
        if comp is None and platform == "windows" and re.search(MINGW_RE, path):
            comp = "mingw"
        if comp is None and platform == "macos" and is_apple_system_lib(path):
            comp = "apple_system"
        if comp is None:
            unknown.append(path)
        else:
            comps.setdefault(comp, {})[path] = members
    for path in sorted(system):
        if platform == "macos" and is_apple_system_lib(path):
            comps.setdefault("apple_system", {})[path] = set()
        else:
            unknown.append(path)
    if unknown:
        raise Refusal("archive(s) in the link with no known notice component (add them to tools/pc/notices.py "
                      "ARCHIVES with their licence): " + ", ".join(unknown))
    return comps


# --- text helpers -------------------------------------------------------------------------------------------------

def read(path):
    if not path.is_file():
        rel = path.relative_to(ROOT) if path.is_relative_to(ROOT) else path
        hint = " (run `make tools`: tools/tools.lock pins it)" if str(rel).startswith("bin/") else ""
        raise Refusal(f"licence source missing: {rel}{hint}")
    return path.read_text(encoding="utf-8", errors="replace")


def cut(path, start, end, include_end=False, strip=r""):
    """The lines of `path` from the first line matching `start` up to the next matching `end` (exclusive unless
    `include_end`), each with the prefix regex `strip` removed."""
    lines = read(path).splitlines()
    i = next((k for k, l in enumerate(lines) if re.search(start, l)), None)
    if i is None:
        raise Refusal(f"marker {start!r} not found in {path.relative_to(ROOT)}")
    j = next((k for k in range(i + 1, len(lines)) if re.search(end, lines[k])), None)
    if j is None:
        raise Refusal(f"end marker {end!r} not found after {start!r} in {path.relative_to(ROOT)}")
    body = lines[i:j + 1 if include_end else j]
    return "\n".join(re.sub(strip, "", l) if strip else l for l in body).strip("\n")


def git_rev(path):
    try:
        return subprocess.run(["git", "-C", str(path), "rev-parse", "HEAD"], capture_output=True, text=True,
                              check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        raise Refusal(f"cannot read the pinned revision of {path.relative_to(ROOT)}")


def lock_url(name):
    import json
    for t in json.loads((ROOT / "tools/tools.lock").read_text())["tools"]:
        if t["name"] == name:
            return t["url"], t.get("sha256", "")
    raise Refusal(f"tools/tools.lock has no {name!r} entry")


def section(title, source, *bodies):
    parts = [RULE, title, f"Source: {source}", RULE, ""]
    for b in bodies:
        parts += [b.rstrip(), ""]
    return "\n".join(parts)


# --- comment blocks (the SDL scan) ---------------------------------------------------------------------------------

def comment_blocks(text):
    """Every /* ... */ block and every run of // lines, as text with the comment markers removed."""
    out = []
    for m in re.finditer(r"/\*.*?\*/", text, re.S):
        lines = m.group(0)[2:-2].splitlines()
        block = "\n".join(re.sub(r"^\s*\*+ ?", "", l).rstrip() for l in lines).strip("\n")
        out.append(block.lstrip(" \t"))  # the text after "/*" on the first line
    run = []
    for l in text.splitlines() + [""]:
        s = l.strip()
        if s.startswith("//"):
            run.append(re.sub(r"^//+ ?", "", s).rstrip())
        elif run:
            out.append("\n".join(run).strip("\n"))
            run = []
    return out


COPYRIGHT_RE = re.compile(r"copyright\s*(\(c\)|©|\d{4}|[A-Z])|no copyright|public domain|copyright law", re.I)


LICENCE_RE = re.compile(r"licen[cs]e|permission|warrant|SPDX", re.I)
LONG_BLOCK = 60


def foreign_notices(files):
    """{block text: [files]}: the comment blocks that hold a copyright or dedication line other than SDL's own."""
    found = {}
    for f in files:
        for b in comment_blocks(f.read_text(encoding="utf-8", errors="replace")):
            if not COPYRIGHT_RE.search(b) or "Sam Lantinga" in b:
                continue
            if len(b.splitlines()) > LONG_BLOCK:  # a long documentation comment: only its notice paragraphs
                b = "\n\n".join(p for p in re.split(r"\n\s*\n", b) if COPYRIGHT_RE.search(p) or LICENCE_RE.search(p))
            found.setdefault(b, []).append(f)
    return found


# SDL's sub-components with a dedicated section (their files are left out of the generic scan)
SDL_DEDICATED = ("src/hidapi/", "src/video/yuv2rgb/", "src/video/stb_image.h")


def sdl_sources(members, sdl_build):
    """The source files of the linked SDL members, from SDL's own build.ninja, with the quoted includes found in the
    SDL tree or its build directory (two levels)."""
    ninja = sdl_build / "build.ninja"
    objsrc = {}
    for line in read(ninja).splitlines():
        m = re.match(r"build (CMakeFiles/SDL3-static\.dir/\S+\.o(?:bj)?): \S+ (\S+)", line)
        if m:
            src = Path(m.group(2).replace("$:", ":"))
            objsrc.setdefault(Path(m.group(1)).name, []).append(src if src.is_absolute() else sdl_build / src)
    missing = sorted(m for m in members if m not in objsrc)
    if missing:
        raise Refusal(f"SDL member(s) without a source in {ninja.relative_to(ROOT)}: {', '.join(missing[:5])}")
    roots = [SDL_SRC.resolve(), sdl_build.resolve()]
    seen = set()

    def walk(p, depth):
        p = p.resolve()
        if p in seen or not p.is_file() or not any(p.is_relative_to(r) for r in roots):
            return
        seen.add(p)
        if depth == 0:
            return
        for inc in re.findall(r'#\s*include\s+"([^"]+)"', p.read_text(encoding="utf-8", errors="replace")):
            for d in (p.parent, SDL_SRC / "src", SDL_SRC / "include"):
                if (d / inc).is_file():
                    walk(d / inc, depth - 1)
                    break

    for m in sorted(members):
        for src in objsrc[m]:
            walk(src, 2)
    return sorted(seen)


# --- the components -------------------------------------------------------------------------------------------------

def mit_permission(license_txt):
    """The MIT permission and disclaimer paragraphs of a licence file (everything after its copyright line)."""
    text = read(license_txt)
    i = text.find("Permission is hereby granted")
    if i < 0:
        raise Refusal(f"no MIT permission text in {license_txt.relative_to(ROOT)}")
    return text[i:].strip()


def sdl_section(members, sdl_build):
    url, sha = lock_url("sdl3-src")
    parts = [section("SDL 3 (Simple DirectMedia Layer), zlib licence", f"{url} (sha256 {sha})", read(SDL_SRC / "LICENSE.txt"))]
    parts.append(section("HIDAPI (in SDL 3), used under its BSD-style licence option",
                         "SDL 3 src/hidapi/LICENSE-bsd.txt (HIDAPI offers GPLv3, BSD-style or its original licence; "
                         "this binary uses the BSD-style one)", read(SDL_SRC / "src/hidapi/LICENSE-bsd.txt")))
    parts.append(section("yuv2rgb (in SDL 3), BSD-3-Clause", "SDL 3 src/video/yuv2rgb/LICENSE",
                         read(SDL_SRC / "src/video/yuv2rgb/LICENSE")))
    parts.append(section("stb_image (in SDL 3), used under its MIT licence alternative", "SDL 3 src/video/stb_image.h",
                         cut(SDL_SRC / "src/video/stb_image.h", r"^ALTERNATIVE A - MIT License", r"^-{20,}|^ALTERNATIVE B")))
    files = [f for f in sdl_sources(members, sdl_build)
             if not any(str(f).startswith(str(SDL_SRC.resolve() / d)) for d in SDL_DEDICATED)]
    notices = foreign_notices(files)
    sdl_build = sdl_build.resolve()
    wayland = any(f.is_relative_to(sdl_build) and "wayland" in f.relative_to(sdl_build).as_posix().lower()
                  for f in files)
    body = []
    for block, where in notices.items():
        names = sorted({(f.relative_to(SDL_SRC.resolve()) if f.is_relative_to(SDL_SRC.resolve())
                         else Path("<SDL build>") / f.relative_to(sdl_build.resolve())).as_posix() for f in where})
        body.append("-- " + ", ".join(names) + "\n\n" + block)
    if any("SPDX-License-Identifier: Apache-2.0" in b for b in notices):
        url, sha = lock_url("apache-2.0-license")
        body.append("-- the Apache License 2.0, named by the SPDX lines above (" + url + ", sha256 " + sha + ")\n\n"
                    + read(APACHE_LICENSE).strip("\n"))
    parts.append(section("Other notices in the SDL 3 sources linked into this binary",
                         f"the comment blocks with a copyright or dedication other than SDL's own in the {len(files)} "
                         f"source files of the {len(members)} SDL archive members this executable links"
                         + (" (generated Wayland protocol code included)" if wayland else ""), *body))
    return "\n".join(parts), len(notices)


FSR1_NOTICE = """Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE."""


def fsr1_section():
    """The AMD FSR 1 MIT notice for the project's own MSL EASU/RCAS port (macOS Metal presenter)."""
    return section("AMD FidelityFX Super Resolution 1 (FSR 1) EASU/RCAS algorithm, MIT licence",
                   "src/pc/gpu/metal/upscaler.metal (the project's own MSL port; no AMD file is fetched or committed)",
                   FSR1_NOTICE)


def apple_system_section(comps):
    """The macOS system-library section: the map's system stubs and frameworks are provided by macOS, not shipped."""
    paths = sorted((comps.get("apple_system") or {}).keys())
    names = []
    for p in paths:
        name = Path(p).name
        for suffix in (".tbd", ".dylib"):
            if name.endswith(suffix):
                name = name[:-len(suffix)]
                break
        names.append(name)
    listed = ", ".join(sorted(set(names))) if names else "(none listed in the map)"
    body = ("macOS and Apple's Xcode toolchain provide these system libraries, frameworks and compiler runtime; they are "
            "not part of this download. The build links Apple's system C/C++ runtime (libSystem, libc++) and frameworks "
            "dynamically, SDL3's macOS backends use system frameworks such as Cocoa, CoreAudio and Metal, and Apple's "
            "libclang_rt.osx toolchain runtime is linked statically. No glibc, GCC runtime or MinGW-w64 runtime is linked "
            "or shipped on macOS.\n\n"
            f"Linked system libraries: {listed}")
    return section("Apple system libraries and frameworks (provided by macOS, not shipped)",
                   "the Mach-O link map (Apple ld -map; SDK stubs and system frameworks)", body)


def chdr_sections(comps):
    rev = git_rev(CHDR)
    src = f"libchdr {rev}"
    out = []
    if "libchdr" in comps:
        out.append(section("libchdr, BSD-3-Clause", f"{src} LICENSE.txt", read(CHDR / "LICENSE.txt")))
        drflac = CHDR / "include/dr_libs/dr_flac.h"
        out.append(section("dr_flac (in libchdr), public domain (Unlicense) or MIT No Attribution", f"{src} include/dr_libs/dr_flac.h",
                           cut(drflac, r"^This software is available as a choice", r"^\*/")))
    if "lzma" in comps:
        out.append(section("LZMA SDK 25.01 (in libchdr), public domain", f"{src} deps/lzma-25.01/LICENSE",
                           read(CHDR / "deps/lzma-25.01/LICENSE")))
    if "miniz" in comps:
        mz = CHDR / "deps/miniz-3.1.1/miniz.c"
        out.append(section("miniz 3.1 (in libchdr)", f"{src} deps/miniz-3.1.1/miniz.c",
                           cut(mz, r"Copyright 2013-2014 RAD Game Tools", r"^\s*\*{20,}/", strip=r"^ \* ?"),
                           cut(mz, r"This is free and unencumbered software", r"unlicense\.org", include_end=True, strip=r"^  ")))
    if "zstd" in comps:
        url, sha = lock_url("zstd-license")
        out.append(section("Zstandard 1.5.7 (in libchdr), used under its BSD licence option",
                           f"{url} (sha256 {sha}); libchdr's amalgamation deps/zstd-1.5.7 refers to it and Zstandard offers "
                           "BSD or GPLv2: this binary uses the BSD licence", read(ZSTD_LICENSE)))
    return out


def imgui_sections():
    rev = git_rev(IMGUI)
    src = f"Dear ImGui {rev}"
    out = [section("Dear ImGui, MIT licence", f"{src} LICENSE.txt", read(IMGUI / "LICENSE.txt"))]
    for h in ("imstb_rectpack.h", "imstb_textedit.h", "imstb_truetype.h"):
        out.append(section(f"{h} (stb, in Dear ImGui), used under its MIT licence alternative", f"{src} {h}",
                           cut(IMGUI / h, r"^ALTERNATIVE A - MIT License", r"^-{20,}|^ALTERNATIVE B")))
    draw = read(IMGUI / "imgui_draw.cpp")
    fonts = re.findall(r"^// (?:Based on ProggyForever.*|MIT [Ll]icense / Copyright.*|Download and more information.*)$",
                       draw, re.M)
    if not any("Tristan Grimmer" in l for l in fonts):
        raise Refusal("the embedded font notices were not found in tools/imgui/imgui_draw.cpp")
    out.append(section("ProggyClean and ProggyForever fonts (embedded in Dear ImGui), MIT licence",
                       f"{src} imgui_draw.cpp (the font sections' notices); the MIT permission text as in Dear ImGui's LICENSE.txt",
                       "\n".join(fonts), mit_permission(IMGUI / "LICENSE.txt")))
    return out


def toolchain_sections(comps, platform, mingw):
    out = []
    if platform == "macos":
        return out
    if platform == "linux":
        gcc = subprocess.run(["gcc", "-dumpfullversion"], capture_output=True, text=True).stdout.strip() or "?"
        major = gcc.split(".")[0]
        cpy = Path(f"/usr/share/doc/gcc-{major}-base/copyright")
        rle_src = f"the host compiler GCC {gcc}: {shown(cpy, mingw)}"
    else:
        cpy = mingw / "usr/share/doc/gcc-mingw-w64-base/copyright"
        rle_src = f"MinGW-w64 GCC: {shown(cpy, mingw)}"
    if "gccrt" in comps:
        out.append(section("GCC runtime libraries (libstdc++, libgcc), GPLv3 with the GCC Runtime Library Exception",
                           rle_src + " (linked statically; the exception lets this executable be conveyed under its own terms)",
                           _rle(cpy)))
    if platform == "linux":
        body = _libc_exception(LIBC_COPYRIGHT)
        if body is None:
            pin = ROOT / "bin/glibc-link-exception"
            body = _pinned_libc_exception(pin)
            source = f"{shown(pin)} (pinned glibc 2.39 stdlib/atexit.c"
        else:
            source = f"{shown(LIBC_COPYRIGHT, mingw)} (the host glibc"
        out.append(section("GNU C Library start files and libc_nonshared.a, LGPL-2.1+ with the link exception",
                           source + "; the C library itself, libc.so.6 and libm.so.6, is the system's shared "
                           "library and is not part of this download)", "LGPL-2.1+-with-link-exception (glibc)\n\n" + body))
    else:
        mcpy = mingw / "usr/share/doc/mingw-w64-common/copyright"
        out.append(section("MinGW-w64 runtime (CRT, winpthreads, import libraries), linked statically",
                           f"{shown(mcpy, mingw)} (the Debian/Ubuntu copyright file of the MinGW-w64 {_mingw_version(mingw)} packages; "
                           "it covers the whole mingw-w64 source tree, of which this executable links the runtime)",
                           read(mcpy)))
    return out


def shown(path, mingw=None):
    """`path` as the notice prints it: never an absolute path of the build host (winnotice1). A file of the repo is
    relative to it, one of the MinGW-w64 prefix is `<MinGW-w64 prefix>/...`, a system file `<system>/...`."""
    p = Path(path)
    for base, label in ((mingw, "<MinGW-w64 prefix>"), (ROOT, None)):
        if base is not None:
            base = Path(base)
            for b in {base, base.resolve()}:
                if p.is_relative_to(b):
                    rel = p.relative_to(b).as_posix()
                    return f"{label}/{rel}" if label else rel
    return "<system>/" + p.as_posix().lstrip("/") if p.is_absolute() else p.as_posix()


# an absolute path where the notice itself names a file (a Source: line, the header): after a blank, "(", a quote or "="
_ABS_PATH_RE = re.compile(r"(?:^|[\s(\"'=])(?:/[A-Za-z_.]|[A-Za-z]:[\\/]|~/)")
# a home folder anywhere in the text, the quoted licence texts included
_HOME_RE = re.compile(r"(?:^|[^\w.-])(?:/home/|/Users/|/root/|[A-Za-z]:[\\/]Users[\\/])")


def host_paths(text, *dirs):
    """The lines of a notice text that name a build-host path: a home folder anywhere, any of `dirs` (the repo root, the
    SDL build, the MinGW-w64 prefix) or the user's home anywhere, an absolute path in a line the generator writes."""
    needles = {str(d) for d in (ROOT, Path.home(), *dirs) if d is not None and len(str(d)) > 1}
    needles |= {str(Path(d).resolve()) for d in needles}
    bad = []
    for n, line in enumerate(text.splitlines(), 1):
        own = line.startswith("Source: ") or n <= HEADER.count("\n") + 1
        if _HOME_RE.search(line) or any(d in line for d in needles) or (own and _ABS_PATH_RE.search(line)):
            bad.append(f"{n}: {line.strip()[:120]}")
    return bad


def _rle(path):
    """The GCC Runtime Library Exception, from its title to the end of its last clause ("No Weakening of GCC Copyleft")."""
    lines = read(path).splitlines()
    i = next((k for k, l in enumerate(lines) if l.strip() == "GCC RUNTIME LIBRARY EXCEPTION"), None)
    j = next((k for k in range(i or 0, len(lines)) if "No Weakening of GCC Copyleft" in lines[k]), None) if i is not None else None
    if j is None:
        raise Refusal(f"the GCC Runtime Library Exception was not found in {path}")
    k = j + 1
    while k < len(lines) and not lines[k].strip():
        k += 1
    while k < len(lines) and lines[k].strip():  # the clause's paragraph
        k += 1
    return "\n".join(lines[i:k]).strip()


def _libc_exception(path):
    """The standalone Debian licence paragraph, if supplied by the host."""
    lines = read(path).splitlines() if path.is_file() else []
    start = next((i for i, l in enumerate(lines) if l == "License: LGPL-2.1+-with-link-exception"
                  and i + 1 < len(lines) and lines[i + 1].startswith(" ")), None)
    if start is None:
        return None
    body = []
    for l in lines[start + 1:]:
        if not l.startswith(" "):
            break
        body.append("" if l.strip() == "." else l[1:])
    if not any("unlimited" in l for l in body):
        raise Refusal(f"the link exception text was not found in {path} (tools/fetch.py supplies the old-layout fallback)")
    return "\n".join(body)


def _pinned_libc_exception(path):
    """Read only the licence header of the pinned libc_nonshared.a source."""
    name = shown(path)
    try:
        data = path.read_bytes()
        _, expected = lock_url(path.name)
    except (OSError, Refusal) as e:
        raise Refusal(f"cannot load {name}: {e} (run tools/fetch.py)") from e
    if hashlib.sha256(data).hexdigest() != expected:
        raise Refusal(f"sha256 mismatch for {name} (run tools/fetch.py)")
    header, end, _ = data.decode("utf-8", errors="replace").partition("*/")
    if not (end and header.startswith("/*") and "In addition to the permissions in the GNU Lesser General Public" in header
            and "unlimited" in header):
        raise Refusal(f"the link exception text was not found in {name} (run tools/fetch.py)")
    return "\n".join(line.strip() for line in header[2:].strip().splitlines())


def _mingw_version(mingw):
    stamp = mingw / ".installed"
    return stamp.read_text().split()[-1] if stamp.is_file() and stamp.read_text().split() else "(pinned)"


HEADER = """THIRD-PARTY NOTICES for Mega Man Legends PC ({platform} x86-64)

This executable is the project's own work (see LICENSE, MIT) statically linked with the third-party components below.
Each section reproduces the licence or notice of one component as found in the pinned source it was built from.
Generated by tools/pc/notices.py from the executable's link map; components linked: {comps}.
It contains no game data: the player supplies their own disc image.
"""

MACOS_HEADER = """THIRD-PARTY NOTICES for Mega Man Legends PC (macOS {arch})

This application bundle is the project's own work (see LICENSE, MIT) linked with the third-party components below.
Each section reproduces the licence or notice of one component as found in the pinned source it was built from.
Generated by tools/pc/notices.py from the executable's Mach-O link map (Apple ld -map); components linked: {comps}.
Apple system libraries and frameworks are provided by macOS and are not included in this download.
It contains no game data: the player supplies their own disc image.
"""


def macos_arch_label(arch=None):
    """The header's architecture label: `arm64` (default), `x86_64` or `universal (arm64 + x86_64)`."""
    arch = arch or "arm64"
    return "universal (arm64 + x86_64)" if arch == "universal" else arch


def generate(map_path, platform, sdl_build, mingw, arch=None):
    map_text = read(map_path)
    if platform == "macos":
        archives, system = macho_link_entries(map_text)
        comps = classify(archives, platform, system)
    else:
        comps = classify(archive_members(map_text), platform)
    sections = []
    nsdl = 0
    if "sdl3" in comps:
        members = set().union(*comps["sdl3"].values())
        sdl, nsdl = sdl_section(members, sdl_build)
        sections.append(sdl)
    sections += chdr_sections(comps)
    if "imgui" in comps:
        sections += imgui_sections()
    if platform == "macos":
        sections.append(fsr1_section())
        sections.append(apple_system_section(comps))
    sections += toolchain_sections(comps, platform, mingw)
    names = ", ".join(c for c in ("sdl3", "libchdr", "lzma", "miniz", "zstd", "imgui", "apple_system",
                                  "gccrt", "glibc", "mingw") if c in comps)
    if platform == "macos":
        text = MACOS_HEADER.format(arch=macos_arch_label(arch), comps=names) + "\n" + "\n".join(sections)
    else:
        text = HEADER.format(platform=platform.capitalize(), comps=names) + "\n" + "\n".join(sections)
    bad = host_paths(text, sdl_build, mingw)
    if bad:
        raise Refusal("the notice names a build-host path (make it relative or symbolic): " + "; ".join(bad[:5]))
    return text.rstrip() + "\n", comps, nsdl


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--map", required=True, type=Path,
                    help="GNU ld -Map (Linux/Windows) or Apple ld -map (macOS) file of the shipped executable")
    ap.add_argument("--platform", choices=("linux", "windows", "macos"), default="linux")
    ap.add_argument("--arch", choices=("arm64", "x86_64", "universal"), default=None,
                    help="macOS only: architecture label for the notices header (default arm64)")
    ap.add_argument("--out", type=Path, help="output file (default build/pc/THIRD_PARTY_NOTICES.txt; windows build/win/...)")
    ap.add_argument("--sdl-build", type=Path, help="SDL's CMake build directory (default build/pc/sdl3; windows build/win/sdl3)")
    ap.add_argument("--mingw", type=Path, default=Path(os.environ.get("MML_MINGW", ROOT / "bin/mingw-w64")))
    ap.add_argument("--list", action="store_true", help="print the components and member counts, write nothing")
    a = ap.parse_args(argv)
    sub = "win" if a.platform == "windows" else "pc"
    if a.sdl_build is not None:
        default_sdl = a.sdl_build
    elif a.platform == "macos" and a.arch == "universal":
        default_sdl = ROOT / "build/pc-universal/arm64/sdl3"
    elif a.platform == "macos" and a.arch == "x86_64":
        default_sdl = ROOT / "build/pc-x86_64/sdl3"
    else:
        default_sdl = ROOT / f"build/{sub}/sdl3"
    sdl_build = default_sdl.resolve()
    out = a.out or ROOT / f"build/{sub}/THIRD_PARTY_NOTICES.txt"
    try:
        text, comps, nsdl = generate(a.map, a.platform, sdl_build, a.mingw.resolve(), arch=a.arch)
    except Refusal as e:
        print(f"notices: REFUSED: {e}", file=sys.stderr)
        return 1
    if a.list:
        for c, arcs in comps.items():
            for path, members in arcs.items():
                print(f"{c:8} {len(members):4} {path}")
        print(f"notices: {nsdl} other SDL notice block(s)")
        return 0
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text, encoding="utf-8")
    print(f"notices: wrote {out.relative_to(ROOT) if out.resolve().is_relative_to(ROOT) else out} "
          f"({len(text.splitlines())} lines; components {', '.join(comps)}; {nsdl} other SDL notice blocks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
