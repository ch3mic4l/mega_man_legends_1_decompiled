"""Pure-C GPU capability/resource policy (src/pc/gpu/cap_policy.{c,h}, issue #24): host arch, GPU vendor, R1 gpu_scale
caps from mocked/inverted device limits and working-set memory, and MetalFX availability on unsupported OS/Intel devices.
No Metal headers or device needed; compiled with the host C compiler."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
CC = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")

PROBE = r'''
#include "cap_policy.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static PcGpuDeviceInfo dev_apple(void) {
    PcGpuDeviceInfo d;
    pc_gpu_device_info_init(&d);
    d.available = 1;
    d.arch = "arm64";
    d.vendor = PC_GPU_VENDOR_APPLE;
    d.unified_memory = 1;
    d.max_texture_dim = 16384;
    d.recommended_working_set = 16ull * 1024 * 1024 * 1024;
    return d;
}

static void test_arch_vendor(void) {
    const char *arch = pc_gpu_arch_name();
    CHECK(strcmp(arch, "arm64") == 0 || strcmp(arch, "x86_64") == 0);
    CHECK(strcmp(pc_gpu_vendor_name(PC_GPU_VENDOR_APPLE), "apple") == 0);
    CHECK(strcmp(pc_gpu_vendor_name(PC_GPU_VENDOR_INTEL), "intel") == 0);
    CHECK(strcmp(pc_gpu_vendor_name(PC_GPU_VENDOR_AMD), "amd") == 0);
    CHECK(strcmp(pc_gpu_vendor_name(PC_GPU_VENDOR_UNKNOWN), "unknown") == 0);
    CHECK(pc_gpu_vendor_parse("Apple M1 Max") == PC_GPU_VENDOR_APPLE);
    CHECK(pc_gpu_vendor_parse("INTEL(R) UHD Graphics 630") == PC_GPU_VENDOR_INTEL);
    CHECK(pc_gpu_vendor_parse("AMD Radeon Pro 5500M") == PC_GPU_VENDOR_AMD);
    CHECK(pc_gpu_vendor_parse("Radeon RX 6800") == PC_GPU_VENDOR_AMD);
    CHECK(pc_gpu_vendor_parse("Generic GPU") == PC_GPU_VENDOR_UNKNOWN);
    CHECK(pc_gpu_vendor_parse(NULL) == PC_GPU_VENDOR_UNKNOWN);
    CHECK(pc_gpu_default_max_texture_dim(PC_GPU_VENDOR_APPLE) == 16384);
    CHECK(pc_gpu_default_max_texture_dim(PC_GPU_VENDOR_AMD) == 16384);
    CHECK(pc_gpu_default_max_texture_dim(PC_GPU_VENDOR_INTEL) == 8192);
    CHECK(pc_gpu_default_max_texture_dim(PC_GPU_VENDOR_UNKNOWN) == 8192);
}

static void test_scale_policy(void) {
    PcGpuDeviceInfo d = dev_apple();
    PcGpuScalePolicy p;
    char why[64];

    /* Normal Apple silicon: the existing 8x cap and min(recommended/4, 512 MiB) budget at normal scales. */
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_scale == 8 && p.max_texture_dim == 16384 && p.budget_bytes == 512ull * 1024 * 1024);
    CHECK(p.reason[0] == 0);
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 4 && why[0] == 0);
    CHECK(pc_gpu_scale_clamp_with_policy(8, &d, 12, &p, why, sizeof(why)) == 8 && why[0] == 0);
    CHECK(pc_gpu_scale_clamp_with_policy(99, &d, 12, &p, why, sizeof(why)) == 8 &&
          strstr(why, "maximum") != NULL);
    CHECK(pc_gpu_scale_clamp_with_policy(0, &d, 12, &p, why, sizeof(why)) == 1);
    CHECK(pc_gpu_scale_clamp_with_policy(-4, &d, 12, &p, why, sizeof(why)) == 1);

    /* Intel: conservative 4x cap and 256 MiB maximum budget. */
    d = dev_apple();
    d.arch = "x86_64";
    d.vendor = PC_GPU_VENDOR_INTEL;
    d.max_texture_dim = pc_gpu_default_max_texture_dim(PC_GPU_VENDOR_INTEL);
    d.recommended_working_set = 4ull * 1024 * 1024 * 1024;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_scale == 4 && p.max_texture_dim == 8192 && p.budget_bytes == 256ull * 1024 * 1024);
    CHECK(strstr(p.reason, "Intel") != NULL);
    CHECK(pc_gpu_scale_clamp_with_policy(8, &d, 12, &p, why, sizeof(why)) == 4 &&
          strstr(why, "Intel") != NULL);
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 4 && why[0] == 0);
    CHECK(pc_gpu_scale_clamp_with_policy(3, &d, 12, &p, why, sizeof(why)) == 3 && why[0] == 0);

    /* Intel without a reported working set (0) still gets a safe finite budget, not "unlimited". */
    d.recommended_working_set = 0;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.budget_bytes == 128ull * 1024 * 1024 && p.max_scale == 4);
    /* A 1-byte working set must clamp to 1x, not overflow to an unlimited 0 budget. */
    d.recommended_working_set = 1;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.budget_bytes == 1);
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 1);
    CHECK(strstr(why, "memory") != NULL);

    /* Low-memory Apple device: recommended = 64 MiB -> 16 MiB budget: 4x -> 1x (6 MiB fits, 24 MiB at 2x does not). */
    d = dev_apple();
    d.recommended_working_set = 64ull * 1024 * 1024;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.budget_bytes == 16ull * 1024 * 1024 && p.max_scale == 8);
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 1);
    CHECK(strstr(why, "memory") != NULL);
    /* 2x needs 24 MiB; 256 MiB recommended -> 64 MiB budget allows 2x but not 3x (54 MiB? 3x=54 MiB fits -> 3x; 4x=96 MiB does not). */
    d.recommended_working_set = 256ull * 1024 * 1024;
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 3);

    /* Discrete / AMD: conservative 6x cap and 384 MiB maximum budget. */
    d = dev_apple();
    d.arch = "x86_64";
    d.vendor = PC_GPU_VENDOR_AMD;
    d.unified_memory = 0;
    d.recommended_working_set = 8ull * 1024 * 1024 * 1024;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_scale == 6 && p.budget_bytes == 384ull * 1024 * 1024);
    CHECK(strstr(p.reason, "discrete") != NULL);
    CHECK(pc_gpu_scale_clamp_with_policy(8, &d, 12, &p, why, sizeof(why)) == 6 &&
          strstr(why, "discrete") != NULL);

    /* Unknown vendor on x86_64 unified: conservative 4x cap. */
    d = dev_apple();
    d.arch = "x86_64";
    d.vendor = PC_GPU_VENDOR_UNKNOWN;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_scale == 4 && strstr(p.reason, "x86_64") != NULL);

    /* Inverted/absurd parameters: zero or huge texture limit sanitized to 16384; zero/bytes BPP handled; huge WS capped. */
    d = dev_apple();
    d.max_texture_dim = 0;
    d.recommended_working_set = ~0ull;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_texture_dim == 16384 && p.budget_bytes == 512ull * 1024 * 1024);
    d.max_texture_dim = 0xFFFFFFFFu;
    pc_gpu_scale_policy(&d, 12, &p);
    CHECK(p.max_texture_dim == 16384);
    d.max_texture_dim = 2048;   /* 1024*N <= 2048 -> N <= 2 */
    CHECK(pc_gpu_scale_clamp_with_policy(4, &d, 12, &p, why, sizeof(why)) == 2 &&
          strstr(why, "texture") != NULL);
    d = dev_apple();
    pc_gpu_scale_policy(&d, 0, &p);
    CHECK(p.budget_bytes == 512ull * 1024 * 1024);
    /* NULL device is handled like a default Apple device. */
    pc_gpu_scale_policy(NULL, 12, &p);
    CHECK(p.max_scale == 8 && p.budget_bytes == 512ull * 1024 * 1024);
    CHECK(pc_gpu_scale_clamp_with_policy(4, NULL, 12, NULL, why, sizeof(why)) == 4 && why[0] == 0);
}

static void test_metalfx_policy(void) {
    PcGpuDeviceInfo d = dev_apple();
    PcMetalFxProbe probe = {1, 1, 1, 1};
    PcMetalFxCaps c;

    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 1 && c.temporal == 1 && c.temporal_reactive == 1 && c.reason[0] == 0);

    /* macOS 11/12: the framework is unavailable, even if a mocked device says yes. */
    probe.os_supports = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 0 && c.temporal == 0 && c.temporal_reactive == 0);
    CHECK(strstr(c.reason, "macOS 13") != NULL);

    /* Intel: greyed even when a mocked supportsDevice bool is inverted to 1. */
    probe.os_supports = 1;
    d.arch = "x86_64";
    d.vendor = PC_GPU_VENDOR_INTEL;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 0 && c.temporal == 0 && c.temporal_reactive == 0);
    CHECK(strstr(c.reason, "Intel") != NULL);

    /* Unsupported device, negative/inverted bools. */
    d = dev_apple();
    probe.device_supports_spatial = 0;
    probe.device_supports_temporal = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 0 && c.temporal == 0 && strstr(c.reason, "does not support") != NULL);
    probe.device_supports_spatial = -1;
    probe.device_supports_temporal = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 0 && c.temporal == 0);

    /* Only spatial available: temporal greyed with a Temporal reason. */
    probe.device_supports_spatial = 1;
    probe.device_supports_temporal = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 1 && c.temporal == 0 && c.temporal_reactive == 0);
    CHECK(strstr(c.reason, "Temporal") != NULL);

    /* Temporal available without macOS 14.4: available but no reactive mask. */
    probe.device_supports_spatial = 1;
    probe.device_supports_temporal = 1;
    probe.os_reactive_mask = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 1 && c.temporal == 1 && c.temporal_reactive == 0 && c.reason[0] == 0);

    /* No Metal device at all. */
    d.available = 0;
    pc_metal_fx_caps_policy(&d, &probe, &c);
    CHECK(c.spatial == 0 && c.temporal == 0 && strstr(c.reason, "no Metal device") != NULL);
    pc_metal_fx_caps_policy(NULL, &probe, &c);
    CHECK(c.spatial == 0 && strstr(c.reason, "no Metal device") != NULL);
}

int main(void) {
    test_arch_vendor();
    test_scale_policy();
    test_metalfx_policy();
    printf("cap_policy: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
'''


@pytest.mark.skipif(CC is None, reason="no host C compiler")
def test_gpu_cap_and_metalfx_policy_with_mocked_devices(tmp_path):
    src = tmp_path / "probe.c"
    src.write_text(PROBE)
    stubs = tmp_path / "stubs.c"
    stubs.write_text('unsigned char g_arena[4];\nunsigned char g_arena_end[4];\n'
                     'void ps1_fatal(const char *fmt, ...) { (void)fmt; __builtin_trap(); }\n')
    exe = tmp_path / "probe"
    cmd = [CC, "-std=gnu17", "-O2", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-fno-strict-aliasing",
           "-fwrapv", "-fcommon", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu",
           str(src), str(stubs), str(PC / "gpu/cap_policy.c"), str(PC / "gpu/gpu_front.c"),
           str(PC / "gpu/flicker.c"), str(PC / "gpu/gpu_soft.c"), str(PC / "gpu/gpu_classic.c"),
           "-lm", "-o", str(exe)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr
    p = subprocess.run([str(exe)], cwd=ROOT, capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    assert "0 failed" in p.stdout


def test_cap_policy_source_is_in_the_runtime_build():
    text = (ROOT / "tools/pc/configure_pc.py").read_text()
    assert 'RUNTIME_PREFIX = "src/pc/"' in text
    assert (PC / "gpu/cap_policy.c").is_file() and (PC / "gpu/cap_policy.h").is_file()
