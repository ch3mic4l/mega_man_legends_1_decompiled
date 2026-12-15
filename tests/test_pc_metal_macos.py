"""macOS-only tests for the provisional Metal presenter (issue #18): the C-only interface header, Objective-C++
compile with the Darwin build's strict flags, MSL shader precompile, a headless MetalFX/capability probe and a
small offscreen Metal shader/pipeline render+readback. Skipped on non-Darwin hosts and when no Metal device exists."""
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
METAL = ROOT / "src/pc/gpu/metal"
PRESENTER_C = ROOT / "src/pc/gpu/presenter.c"
PRESENTER_MM = METAL / "metal_presenter.mm"
SHADER = METAL / "presenter.metal"
BUILD_SHADER = ROOT / "tools/pc/build_metal_shader.py"
SDL_INSTALL = ROOT / "build/pc/sdl3/install"

pytestmark = pytest.mark.skipif(sys.platform != "darwin", reason="macOS Metal presenter tests")

CLANG = shutil.which("clang")
CLANGXX = shutil.which("clang++") or CLANG
METAL_LIBS = ["-framework", "Metal", "-framework", "Foundation", "-framework", "QuartzCore", "-Wl,-weak_framework,MetalFX"]


def run(args, **kwargs):
    return subprocess.run(args, cwd=ROOT, capture_output=True, text=True, timeout=180, **kwargs)


def sdl_include():
    for path in (SDL_INSTALL / "include", ROOT / "bin/sdl3-src/include"):
        if (path / "SDL3/SDL.h").is_file():
            return path
    pytest.skip("SDL3 headers are not available")


def sdl_static_libs():
    if not (SDL_INSTALL / "lib/pkgconfig/sdl3.pc").is_file() or shutil.which("pkg-config") is None:
        pytest.skip("built SDL3 pkg-config is required")
    env = dict(os.environ, PKG_CONFIG_PATH=str(SDL_INSTALL / "lib/pkgconfig"))
    r = run(["pkg-config", "--static", "--libs", "sdl3"], env=env)
    if r.returncode != 0:
        pytest.skip("SDL3 pkg-config failed: " + r.stderr.strip())
    return shlex.split(r.stdout)


def cflags():
    return ["-std=gnu17", "-O2", "-g", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-fno-strict-aliasing",
            "-fwrapv", "-fcommon", "-fdata-sections", "-ffunction-sections", "-Wall", "-Wextra", "-Werror",
            "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", "-Isrc/pc/gte", "-Isrc/pc/cd", "-Isrc/pc/data",
            "-Isrc/pc/card", "-Isrc/pc/sdl", "-Isrc/pc/spu", "-Isrc/pc/gpu/metal"]


def objcxxflags():
    flags = [f for f in cflags() if not f.startswith("-std=")]
    return [*flags, "-std=gnu++17", f"-I{sdl_include()}", "-mmacosx-version-min=11.0"]


def compile_c(src, obj, extra=()):
    r = run([CLANG, *cflags(), *extra, "-c", str(src), "-o", str(obj)])
    assert r.returncode == 0, r.stderr


def compile_mm(src, obj):
    r = run([CLANGXX, *objcxxflags(), "-c", str(src), "-o", str(obj)])
    assert r.returncode == 0, r.stderr


def test_metal_interface_header_is_c_only():
    import re
    text = (METAL / "metal_presenter.h").read_text()
    code = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    code = re.sub(r"//[^\n]*", "", code)
    for banned in ("Metal/", "MetalFX/", "#import", "id<", "CAMetalLayer", "MTLDevice", "SDL_Window", "MTLRender"):
        assert banned not in code, banned
    assert "#ifdef __cplusplus" in text and "PcMetalPresenter" in text


def test_objcxx_presenter_compiles_with_darwin_flags(tmp_path):
    if CLANGXX is None:
        pytest.skip("no clang++")
    obj = tmp_path / "metal_presenter.o"
    compile_mm(PRESENTER_MM, obj)
    assert obj.stat().st_size > 0


def test_metal_shader_precompiles_or_falls_back(tmp_path):
    out = tmp_path / "presenter.metallib"
    r = run([str(ROOT / ".venv/bin/python"), str(BUILD_SHADER), str(SHADER), str(out)])
    assert r.returncode == 0, r.stdout + r.stderr
    assert out.is_file()
    if out.stat().st_size == 0:
        assert "runtime MSL source fallback" in r.stderr
        pytest.skip("Metal command-line toolchain unavailable; runtime shader source fallback is used")
    assert out.read_bytes()[:4] == b"MTLB"
    source = SHADER.read_text()
    assert "pc_presenter_vertex" in source and "pc_presenter_fragment" in source
    mm = PRESENTER_MM.read_text()
    assert "pc_presenter_vertex" in mm and "pc_presenter_fragment" in mm


def test_embedded_shader_matches_presenter_metal():
    """The runtime-source fallback in metal_presenter.mm is an exact copy of presenter.metal."""
    import ast
    import re
    mm = PRESENTER_MM.read_text()
    body = re.search(r"static const char kMetalShaderSource\[\] =(.*?);\n", mm, re.S)
    assert body is not None
    parts = re.findall(r'"((?:\\.|[^"\\])*)"', body.group(1))
    embedded = "".join(ast.literal_eval('"' + p + '"') for p in parts)
    assert embedded == SHADER.read_text()


def test_shader_builder_falls_back_without_toolchain(tmp_path):
    out = tmp_path / "presenter.metallib"
    r = run([str(ROOT / ".venv/bin/python"), str(BUILD_SHADER), str(SHADER), str(out)], env={"PATH": ""})
    assert r.returncode == 0, r.stdout + r.stderr
    assert out.is_file() and out.stat().st_size == 0
    assert "runtime MSL source fallback" in r.stderr


def test_metal_capabilities_and_metalfx_probe(tmp_path):
    if CLANG is None or CLANGXX is None:
        pytest.skip("no clang/clang++")
    libs = sdl_static_libs()
    probe = tmp_path / "caps.c"
    probe.write_text(r'''
#include "metal_presenter.h"
#include <stdio.h>
int main(void) {
    PcMetalCaps c;
    pc_metal_query_caps(&c);
    printf("pc-metal-caps: available=%d device=%s family=%s spatial=%d temporal=%d reason=%s\n",
           c.available, c.device_name, c.family, c.metal_fx_spatial, c.metal_fx_temporal, c.reason);
    printf("pc-metal-available=%d\n", pc_metal_available());
    return c.available ? 0 : 77;
}
''')
    obj_c = tmp_path / "caps.o"
    obj_p = tmp_path / "presenter.o"
    obj_m = tmp_path / "metal_presenter.o"
    compile_c(probe, obj_c, [f"-I{sdl_include()}"])
    compile_c(PRESENTER_C, obj_p)
    compile_mm(PRESENTER_MM, obj_m)
    exe = tmp_path / "caps"
    r = run([CLANGXX, str(obj_c), str(obj_p), str(obj_m), *libs, *METAL_LIBS, "-lm", "-o", str(exe)])
    assert r.returncode == 0, r.stderr
    p = run([str(exe)])
    if p.returncode == 77:
        pytest.skip("no Metal device available on this host")
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-metal-caps: available=1" in p.stdout
    assert "pc-metal-available=1" in p.stdout
    assert "device=" in p.stdout and "family=" in p.stdout


OFFSCREEN_PROBE = r'''
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc != 2) return 2;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device == nil) { printf("no metal device\n"); return 77; }
        NSError *err = nil;
        id<MTLLibrary> lib = [device newLibraryWithFile:[NSString stringWithUTF8String:argv[1]] error:&err];
        if (lib == nil) {
            fprintf(stderr, "library: %s\n", [[err localizedDescription] UTF8String]);
            return 1;
        }
        id<MTLFunction> vs = [lib newFunctionWithName:@"pc_presenter_vertex"];
        id<MTLFunction> fs = [lib newFunctionWithName:@"pc_presenter_fragment"];
        if (vs == nil || fs == nil) { fprintf(stderr, "missing entry points\n"); return 1; }
        MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
        pd.vertexFunction = vs;
        pd.fragmentFunction = fs;
        pd.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
        id<MTLRenderPipelineState> pipe = [device newRenderPipelineStateWithDescriptor:pd error:&err];
        if (pipe == nil) {
            fprintf(stderr, "pipeline: %s\n", [[err localizedDescription] UTF8String]);
            return 1;
        }
        MTLSamplerDescriptor *sd = [[MTLSamplerDescriptor alloc] init];
        sd.minFilter = MTLSamplerMinMagFilterNearest;
        sd.magFilter = MTLSamplerMinMagFilterNearest;
        sd.sAddressMode = MTLSamplerAddressModeClampToEdge;
        sd.tAddressMode = MTLSamplerAddressModeClampToEdge;
        id<MTLSamplerState> sampler = [device newSamplerStateWithDescriptor:sd];

        MTLTextureDescriptor *idsc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                       width:1 height:1 mipmapped:NO];
        idsc.usage = MTLTextureUsageShaderRead;
        idsc.storageMode = MTLStorageModeShared;
        id<MTLTexture> input = [device newTextureWithDescriptor:idsc];
        uint8_t red[4] = {255, 0, 0, 255};
        [input replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:red bytesPerRow:4];

        MTLTextureDescriptor *odsc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                       width:4 height:4 mipmapped:NO];
        odsc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        odsc.storageMode = MTLStorageModeShared;
        id<MTLTexture> output = [device newTextureWithDescriptor:odsc];
        id<MTLCommandQueue> queue = [device newCommandQueue];
        id<MTLCommandBuffer> cmd = [queue commandBuffer];
        MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = output;
        pass.colorAttachments[0].loadAction = MTLLoadActionClear;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        pass.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
        id<MTLRenderCommandEncoder> enc = [cmd renderCommandEncoderWithDescriptor:pass];
        [enc setRenderPipelineState:pipe];
        [enc setFragmentTexture:input atIndex:0];
        [enc setFragmentSamplerState:sampler atIndex:0];
        struct { float x0, y0, x1, y1; } rect = {-0.5f, -0.5f, 0.5f, 0.5f};
        [enc setFragmentBytes:&rect length:sizeof(rect) atIndex:1];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc endEncoding];
        [cmd commit];
        [cmd waitUntilCompleted];
        if ([cmd status] != MTLCommandBufferStatusCompleted) {
            fprintf(stderr, "command buffer failed\n");
            return 1;
        }
        uint8_t got[4 * 4 * 4];
        memset(got, 0xAA, sizeof(got));
        [output getBytes:got bytesPerRow:4 * 4 fromRegion:MTLRegionMake2D(0, 0, 4, 4) mipmapLevel:0];
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) {
                const uint8_t *p = &got[(y * 4 + x) * 4];
                int center = (x == 1 || x == 2) && (y == 1 || y == 2);
                if (center) {
                    if (p[0] != 255 || p[1] != 0 || p[2] != 0 || p[3] != 255) {
                        fprintf(stderr, "center (%d,%d) = %u,%u,%u,%u\n", x, y, p[0], p[1], p[2], p[3]);
                        return 1;
                    }
                } else if (p[0] != 0 || p[1] != 0 || p[2] != 0 || p[3] != 255) {
                    fprintf(stderr, "bar (%d,%d) = %u,%u,%u,%u\n", x, y, p[0], p[1], p[2], p[3]);
                    return 1;
                }
            }
        }
        puts("pc-metal-offscreen: PASS");
    }
    return 0;
}
'''


def test_offscreen_metal_shader_render_and_readback(tmp_path):
    """Compile our MSL to .metallib, draw the fullscreen triangle into a 4x4 offscreen target with black bars,
    and read it back: verifies the shader, nearest sampling, rect mapping and clear colour headlessly."""
    if CLANG is None or CLANGXX is None:
        pytest.skip("no clang/clang++")
    metallib = tmp_path / "presenter.metallib"
    r = run([str(ROOT / ".venv/bin/python"), str(BUILD_SHADER), str(SHADER), str(metallib)])
    assert r.returncode == 0, r.stdout + r.stderr
    if metallib.stat().st_size == 0:
        pytest.skip("Metal command-line toolchain unavailable")
    src = tmp_path / "offscreen.mm"
    src.write_text(OFFSCREEN_PROBE)
    exe = tmp_path / "offscreen"
    r = run([CLANGXX, "-std=gnu++17", "-O2", "-Wall", "-Wextra", "-Werror", "-fno-objc-arc",
             "-mmacosx-version-min=11.0", str(src), *METAL_LIBS, "-o", str(exe)])
    assert r.returncode == 0, r.stderr
    p = run([str(exe), str(metallib)])
    if p.returncode == 77:
        pytest.skip("no Metal device available on this host")
    assert p.returncode == 0, p.stdout + p.stderr
    assert "pc-metal-offscreen: PASS" in p.stdout
