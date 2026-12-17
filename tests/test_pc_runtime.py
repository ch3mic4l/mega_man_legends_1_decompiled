"""The PC runtime without SDL3 (src/pc/runtime/): address translation, its fatal errors, and the arena linker script,
built with the host gcc from a tiny driver program (no game data, no matching build)."""
import os
import resource
import shutil
import signal
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src" / "pc" / "runtime"
pytestmark = [pytest.mark.skipif(shutil.which("gcc") is None, reason="needs the host gcc"),
              pytest.mark.skipif(sys.platform == "darwin", reason="Linux GNU ld arena script tests; Darwin is covered by test_pc_runtime_macos.py")]

DRIVER = r"""
#include "ps1ptr.h"
#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

PRIM_BUF(prim_a, PRIM_A_SIZE);
PRIM_BUF(prim_b, 12);

/* with HOOK in the environment the fatal path is a hook that prints the message and exits 86 (an abort() costs about a
 * second here: the distribution's crash handler), otherwise the default path runs: abort */
static void hook(const char *message) {
    fprintf(stderr, "ps1: %s\n", message);
    _exit(86);
}

/* to HEX: ps1_to_host(HEX) as ram+OFF, scratch+OFF or null; from ram|scratch|arena|prim|stack OFF: the way back;
 * info: the arena's numbers */
int main(int argc, char **argv) {
    if (getenv("HOOK")) ps1_set_fatal_hook(hook);
    if (argc >= 3 && !strcmp(argv[1], "to")) {
        u8 *p = ps1_to_host((u32)strtoul(argv[2], 0, 16));
        if (p == NULL) puts("null");
        else if (p >= ps1ram && p < ps1ram + PS1_RAM_SIZE) printf("ram+%lx\n", (unsigned long)(p - ps1ram));
        else if (p >= g_scratch && p < g_scratch + PS1_SCRATCH_SIZE) printf("scratch+%lx\n", (unsigned long)(p - g_scratch));
        else puts("elsewhere");
    } else if (argc >= 4 && !strcmp(argv[1], "from")) {
        unsigned long off = strtoul(argv[3], 0, 16);
        const void *p = !strcmp(argv[2], "ram") ? (const void *)(ps1ram + off)
                      : !strcmp(argv[2], "scratch") ? (const void *)(g_scratch + off)
                      : !strcmp(argv[2], "prim") ? (const void *)(prim_a + off) : (const void *)&off;
        printf("%08x\n", (unsigned)ps1_from_host(p));
    } else if (argc >= 3 && !strcmp(argv[1], "arenaoff")) {
        unsigned long off = strtoul(argv[2], 0, 16);
        printf("%x\n", (unsigned)ps1_arena_off(g_arena + off));
    } else if (argc >= 2 && !strcmp(argv[1], "info")) {
        printf("%d %lx %lx %lx %d %d\n", (u8 *)g_arena == ps1ram, (unsigned long)(g_arena_end - g_arena),
               (unsigned long)(prim_a - g_arena), (unsigned long)(prim_b - g_arena), (int)((unsigned long)prim_a % 4),
               (int)((unsigned long)ps1ram % 4096));
    }
    return 0;
}
"""


def build(tmp_path, prim_size=256, extra_ld=None):
    """Compile ps1ram.c, finalizer.c (ps1_fatal calls it since c80372700) and the driver, link with arena.ld; returns
    (path or None, CompletedProcess of the link)."""
    flags = ["-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-pie",
             "-fcommon", "-fdata-sections", "-ffunction-sections", f"-DPRIM_A_SIZE={prim_size}",
             f"-I{ROOT / 'include'}", f"-I{RUNTIME}"]
    (tmp_path / "driver.c").write_text(DRIVER)
    for src, obj in ((RUNTIME / "ps1ram.c", "ps1ram.o"), (RUNTIME / "finalizer.c", "finalizer.o"), (tmp_path / "driver.c", "driver.o")):
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(tmp_path / obj)], check=True)
    exe = tmp_path / "driver"
    link = subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), str(tmp_path / "driver.o"),
                           str(tmp_path / "ps1ram.o"), str(tmp_path / "finalizer.o"), "-T", str(RUNTIME / "arena.ld"), *(extra_ld or [])],
                          capture_output=True, text=True)
    return (exe if link.returncode == 0 else None), link


@pytest.fixture(scope="module")
def driver(tmp_path_factory):
    exe, link = build(tmp_path_factory.mktemp("rt"))
    assert exe, link.stderr
    return exe


def no_core():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))      # an abort() is expected: no core dump (apport is slow)


def run(exe, *args, hook=False):
    env = dict(os.environ, HOOK="1") if hook else None
    return subprocess.run([str(exe), *args], capture_output=True, text=True, preexec_fn=no_core, env=env)


def out(exe, *args):
    r = run(exe, *args)
    assert r.returncode == 0, r.stderr
    return r.stdout.strip()


def test_ram_views_translate_to_the_same_byte(driver):
    assert out(driver, "to", "80000000") == "ram+0"
    assert out(driver, "to", "800b51b0") == "ram+b51b0"
    assert out(driver, "to", "801fffff") == "ram+1fffff"
    assert out(driver, "to", "a0000000") == "ram+0"           # KSEG1: the same RAM
    assert out(driver, "to", "a01b51b0") == "ram+1b51b0"
    assert out(driver, "to", "80200000") == "ram+0"           # the mirrors through the first 8 MB (psx-spx, R14)
    assert out(driver, "to", "806b51b0") == "ram+b51b0"
    assert out(driver, "to", "807fffff") == "ram+1fffff"
    assert out(driver, "to", "a0400010") == "ram+10"
    assert out(driver, "to", "0") == "null"
    assert out(driver, "to", "1f800000") == "scratch+0"
    assert out(driver, "to", "1f801fff") == "scratch+1fff"
    assert out(driver, "from", "ram", "b51b0") == "800b51b0"
    assert out(driver, "from", "ram", "1fffff") == "801fffff"
    assert out(driver, "from", "scratch", "48") == "1f800048"


@pytest.mark.parametrize("addr", ["80800000", "a0800000", "809fffff", "1000", "1fffff", "1f7fffff", "1f802000", "ffffffff",
                                  "12345678", "7fffffff", "9fffffff", "bfc00000"])
def test_any_other_address_is_fatal_and_names_the_value(driver, addr):
    r = run(driver, "to", addr, hook=True)
    assert r.returncode == 86, (r.returncode, r.stderr)
    assert f"0x{int(addr, 16):08x}" in r.stderr and r.stderr.startswith("ps1: ps1_to_host:")
    assert r.stdout == ""


def test_the_default_fatal_path_aborts_with_the_message_on_stderr(driver):
    r = run(driver, "to", "deadbeef")
    assert r.returncode == -signal.SIGABRT, (r.returncode, r.stderr)
    assert "ps1: ps1_to_host: address 0xdeadbeef" in r.stderr
    r = run(driver, "from", "stack", "0")
    assert r.returncode == -signal.SIGABRT and "ps1: ps1_from_host: host pointer" in r.stderr


def test_a_host_pointer_outside_the_images_is_fatal(driver):
    for args in (("from", "ram", "200000"), ("from", "scratch", "2000"), ("from", "stack", "0"),
                 ("from", "prim", "0")):
        r = run(driver, *args, hook=True)
        assert r.returncode == 86 and "ps1_from_host" in r.stderr, args


def test_the_arena_is_ps1ram_then_the_prim_buffers(driver):
    same, size, a, b, align_a, align_ram = out(driver, "info").split()
    assert same == "1" and align_ram == "0" and align_a == "0"
    a, b = int(a, 16), int(b, 16)
    assert min(a, b) == 0x200000                              # the first prim buffer follows ps1ram directly
    assert abs(a - b) in (12, 256) and {a, b} & {0x200000}    # the two buffers, back to back (their order is the compiler's)
    assert int(size, 16) == 0x200000 + 256 + 12
    assert out(driver, "arenaoff", "0") == "0"
    assert out(driver, "arenaoff", "200000") == "200000"
    assert out(driver, "arenaoff", "20010b") == "20010b"     # last byte of the prim buffers is in
    assert run(driver, "arenaoff", "20010c", hook=True).returncode == 86   # the arena's end: out
    assert run(driver, "from", "prim", "0", hook=True).returncode == 86    # prim buffers are not PS1 RAM


def test_the_executable_does_not_carry_the_arena(driver):
    assert driver.stat().st_size < 100_000                  # 2 MiB of ps1ram is NOBITS
    sections = subprocess.run(["readelf", "-S", "-W", str(driver)], capture_output=True, text=True).stdout
    line = [ln for ln in sections.splitlines() if ".ps1arena" in ln][0]
    assert "NOBITS" in line


def test_an_arena_over_16_mib_fails_the_link(tmp_path):
    exe, link = build(tmp_path, prim_size=0x1000000)          # ps1ram + 16 MiB
    assert exe is None
    assert "larger than 16 MiB" in link.stderr + link.stdout


def test_an_arena_of_exactly_16_mib_links(tmp_path):
    exe, link = build(tmp_path, prim_size=0x1000000 - 0x200000 - 12)
    assert exe, link.stderr
    assert out(exe, "info").split()[1] == "1000000"


def test_ps1ram_must_be_first(tmp_path):
    # another input in the arena section ahead of ps1ram moves it off the start
    (tmp_path / "pre.c").write_text('char pre[8] __attribute__((section(".ps1ram,\\"aw\\",@nobits#"), aligned(8)));\n')
    subprocess.run(["gcc", "-m64", "-fno-pie", "-c", str(tmp_path / "pre.c"), "-o", str(tmp_path / "pre.o")], check=True)
    exe, link = build(tmp_path, extra_ld=[str(tmp_path / "pre.o")])
    # pre.o is linked after ps1ram.o: ps1ram stays first and the link succeeds; pre.o first must fail
    assert exe is not None
    (tmp_path / "second").mkdir()
    r = subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(tmp_path / "second" / "d"), str(tmp_path / "pre.o"),
                        str(tmp_path / "driver.o"), str(tmp_path / "ps1ram.o"), str(tmp_path / "finalizer.o"), "-T", str(RUNTIME / "arena.ld")],
                       capture_output=True, text=True)
    assert r.returncode != 0 and "ps1ram is not at the start of the arena" in r.stderr
