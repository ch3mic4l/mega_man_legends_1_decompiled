"""The start-up "Loading..." text on the real boot (src/pc/gpu/loading.c): pc_game relinked with a probe in place of the window's present.

The text must be in every picture until the game shows one that is not black, and in none after it; the game's RAM and VRAM must be the
same with and without it. Needs `make pc` and the disc. MML_LOADING_SHOTS=DIR keeps the pictures (game output: never committed).
"""
import os
from pathlib import Path
import shlex
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"

PROBE = r'''
#include "display.h"
#include "gpu_soft.h"
#include "png.h"
#include "video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 ps1ram[];
int __real_pc_loading_start(const u8 *file, size_t size);
int __wrap_pc_loading_start(const u8 *file, size_t size) {
    return getenv("PROBE_NOSTART") ? -1 : __real_pc_loading_start(file, size);
}
int __real_pc_loading_draw(u8 *rgb, u32 *w, u32 *h, u32 vblank);
int __wrap_pc_loading_draw(u8 *rgb, u32 *w, u32 *h, u32 vblank) {
    return getenv("PROBE_OFF") ? 0 : __real_pc_loading_draw(rgb, w, h, vblank);
}

static void shot(const char *name, const u8 *rgb, u32 w, u32 h) {
    char path[4096];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s.png", getenv("PROBE_DIR"), name);
    f = fopen(path, "wb");
    if (f == NULL || pc_png_write_rgb(f, rgb, w, h) != 0 || fclose(f) != 0) abort();
}

/* one line per picture: is the game's own picture black, does the window's differ from it, and the VRAM so far */
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static u8 own[PC_DISPLAY_RGB_MAX];
    static u32 count, crc;
    static int last = -1;
    PcDisplayArea a;
    int black = 1, text;
    size_t i, bytes = (size_t)w * h * 3;
    char name[32];
    (void)v; (void)err; (void)n;
    pc_display_area(&a);
    pc_display_rgb(gpu_soft_vram(), &a, own, sizeof(own));
    for (i = 0; i < (size_t)a.w * a.h * 3 && black; i++) black = own[i] == 0;
    text = a.w != w || a.h != h || memcmp(own, rgb, bytes) != 0;
    crc = pc_png_crc32(crc, (const u8 *)gpu_soft_vram(), 1024 * 512 * 2);
    count++;
    printf("picture %u %ux%u black=%d text=%d\n", count, w, h, black, text);
    if (text != last || count == 25 || count == 45) {
        snprintf(name, sizeof(name), "picture%u", count);
        shot(name, rgb, w, h);
    }
    last = text;
    if (count == 700) {
        printf("state vram=%08x ram=%08x\n", crc, pc_png_crc32(0, ps1ram, 0x200000));
        fflush(stdout);
        _Exit(0);
    }
    return 0;
}
'''


def run(args, **kwargs):
    return subprocess.run(args, cwd=ROOT, capture_output=True, text=True, timeout=300, **kwargs)


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    build = Path("build/pc")
    if not (ROOT / build / "pc_game").is_file() or not DISC.is_file():
        pytest.skip("make pc and the disc first")
    work = tmp_path_factory.mktemp("loading")
    source, obj, program = work / "probe.c", work / "probe.o", work / "probe"
    source.write_text(PROBE)
    commands = run(["ninja", "-f", str(build / "build.ninja"), "-t", "commands", str(build / "pc_game")])
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    front = str(build / "obj/src/pc/game/frontend.o")
    cc = shlex.split(next(line for line in lines if f"-o {front}" in line))
    cc[cc.index("src/pc/game/frontend.c")] = str(source)
    cc[cc.index("-o") + 1] = str(obj)
    cc[cc.index("-MF") + 1] = str(work / "probe.d")
    result = run(cc)
    assert result.returncode == 0, result.stderr
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    sdl = run(["pkg-config", "--static", "--libs", "sdl3"],
              env={**os.environ, "PKG_CONFIG_PATH": str(ROOT / "build/pc/sdl3/install/lib/pkgconfig")})
    assert sdl.returncode == 0 and pkg in lines[-1], sdl.stderr
    link = shlex.split(lines[-1].replace(pkg, sdl.stdout.strip()))
    link[link.index("-o") + 1] = str(program)
    link.insert(link.index(front), str(obj))
    link += ["-Wl,--wrap=pc_video_present", "-Wl,--wrap=pc_loading_draw", "-Wl,--wrap=pc_loading_start"]
    result = run(link)
    assert result.returncode == 0, result.stderr
    return program


def boot(program, shots, started=True, **env):
    shots.mkdir(parents=True, exist_ok=True)
    p = run([str(program), "--chd", str(DISC), "--window", "--no-card1", "--no-audio"],
            env={**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software", "PROBE_DIR": str(shots), **env})
    assert p.returncode == 0, (p.returncode, p.stdout[-500:], p.stderr)
    assert ("no Loading text" in p.stderr) != started, p.stderr[-500:]
    lines = p.stdout.splitlines()
    pictures = [line.split("black=")[1].split(" text=") for line in lines if line.startswith("picture ")]
    return [(b == "1", t == "1") for b, t in pictures], next(line for line in lines if line.startswith("state "))


def test_text_shows_while_the_first_load_is_black_and_changes_nothing_else(probe, tmp_path):
    pictures, state = boot(probe, Path(os.environ.get("MML_LOADING_SHOTS", tmp_path / "on")))
    first = next(i for i, (black, _) in enumerate(pictures) if not black)
    print(f"the game's first picture is number {first + 1}; {state}")
    assert first > 60
    assert all(text for _, text in pictures[:first])
    assert not any(text for _, text in pictures[first:])
    control, control_state = boot(probe, tmp_path / "off", PROBE_OFF="1")
    assert not any(text for _, text in control)
    assert state == control_state
    # the font read and pc_loading_start leave the game alone too: the same state when the start is refused (no text at all;
    # the read itself still happens, in the frontend before the call, so this control covers what the start does with it)
    refused, refused_state = boot(probe, tmp_path / "nostart", started=False, PROBE_NOSTART="1")
    assert not any(text for _, text in refused)
    assert state == refused_state
