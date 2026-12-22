"""Exercise the load boundary and presentation policy with synthetic drive and audio events."""
import subprocess
from pathlib import Path


def test_load_boundary(tmp_path):
    root = Path(__file__).resolve().parents[1]
    source = tmp_path / "load.c"
    source.write_text(r"""
#include <assert.h>
#include "fast_loading.h"
#include "options/option_table.h"
static int requested;
int pc_option(PcOptionId id) { assert(id == PC_OPT_FAST_LOADING); return requested; }
#include "cd_drive.h"
#include "cdqueue.h"
#include "cpu_time.h"
#include "snd.h"

u8 D_80098788;
s16 Fade_timer[1];
static int busy = 1, music, cpu = 1, seek, writes;
static PcCdStats stats;

int pc_cpu_time_enabled(void) { return cpu; }
void pc_cpu_time_enable(int on) { cpu = on; ++writes; }
int pc_cd_set_seek_bit(int on) { int old = seek; seek = on; ++writes; return old; }
s32 Cd_is_busy(void) { return busy; }
int pc_snd_seq_playing(s32 a, s32 b) { assert(!a && !b); return music; }
void pc_cd_get_stats(PcCdStats *out) { *out = stats; }

int main(void) {
    pc_fast_loading_pass(1, 0);
    requested = 1;
    pc_fast_loading_pass(2, 0);
    assert(!pc_fast_loading_skip() && !writes);
    pc_fast_loading_pass(3, 0);
    pc_fast_loading_pass(1, 1);
    pc_fast_loading_pass(2, 1);
    assert(!pc_fast_loading_skip() && !writes);
    pc_fast_loading_pass(3, 1);
    pc_fast_loading_pass(1, 3);
    assert(!cpu && seek && pc_fast_loading_skip());
    requested = 0;
    pc_fast_loading_pass(2, 3);
    assert(writes == 2 && pc_fast_loading_skip());
    busy = 0;
    assert(!pc_fast_loading_skip());
    busy = 1;
    D_80098788 = 1;
    assert(!pc_fast_loading_skip());
    D_80098788 = 0;
    Fade_timer[0] = 1;
    assert(!pc_fast_loading_skip());
    Fade_timer[0] = 0;
    music = 1;
    assert(!pc_fast_loading_skip());
    music = 0;
    assert(pc_fast_loading_skip());
    ++stats.xa_to_sink;
    assert(!pc_fast_loading_skip());
    pc_fast_loading_pass(2, 3);
    pc_fast_loading_pass(2, 3);
    assert(!pc_fast_loading_skip());
    pc_fast_loading_pass(3, 3);
    assert(cpu && !seek && writes == 4 && !pc_fast_loading_skip());
    pc_fast_loading_pass(2, 3);
    assert(!pc_fast_loading_skip() && writes == 4);
    pc_fast_loading_pass(3, 3);
    cpu = 0;
    seek = 1;
    requested = 1;
    pc_fast_loading_pass(2, 3);
    assert(pc_fast_loading_skip());
    pc_fast_loading_pass(0, 0);
    assert(!cpu && seek && !pc_fast_loading_skip());
}
""")
    exe = tmp_path / "load"
    subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC",
                    "-Iinclude", "-Isrc/pc/cd", "-Isrc/pc/runtime", "-Isrc/pc/features",
                    source, "src/pc/features/fast_loading.c", "-o", exe], cwd=root, check=True)
    subprocess.run([exe], check=True)
