# P1 • GTE vertex records

The game thread can call `pc_precise_enable(1)` before constructing packets.
The default is off. The disabled hooks test a flag before evaluating arguments.
Disabling releases the destination array. No feature code changes game memory,
selects a renderer or consumes the GPU tap in normal builds.

For each polygon position word, call `pc_precise_lookup(address, packed, &vertex)`
with the **original host address** in the packet, before copying the stream.
On a miss use the game's integer coordinates. A successful lookup copies the
record, so subsequent stores or array growth cannot invalidate the result.

* RTPS and all three RTPT pushes retain the GTE's signed MAC0 screen totals
  divided by 65536 before rounding and clipping. These include the hardware
  reciprocal approximation and IR limits. For an ideal perspective divide use
  the signed view coordinates (44-bit totals divided by 4096), including
  fractional depth in `view[2]`. Guard the near plane before dividing.
* Each projection snapshots RT and TR in control-register order. The eight
  words identify a transform by value even if another matrix is loaded before
  SWC2. Interpolation still needs camera and object load hooks, part or joint,
  allocation generation, previous-pass history and cut detection. Equal
  matrices alone cannot distinguish two moving objects.
* Manual register writes invalidate the corresponding FIFO slot. SXYP shifts
  on write and aliases SXY2 on read. A later SWC2 replaces or invalidates
  the address entry. A CPU overwrite with a different word fails lookup.
  Same-address, same-value CPU reuse within a pass is indistinguishable
  without a writer hook. Allocation failure leaves new addresses as misses.
* `Game_run_frame_loop` in src/main/game.c walks the previous table before
  flipping scratch byte 0 and clearing the new tables. The recorder clears
  lazily on that flip, including at lookup. The 16-bit pass count at +2 can
  advance once between construction and walk. A larger delta discards entries
  even after an even number of flips. Call `pc_precise_clear()` at discontinuities
  such as restoring a state. GTE reset clears records too.

## P5 writer list

Source inspection of src/main/world_draw.c distinguishes two kinds of misses.

* `Tile_split_quad` (1311–1314 and 1340–1342), `Model_split_quad`
  (2184–2187 and its triangle loop) and `Model_split_quad_copy` (3084–3087
  and its triangle loop) copy indexed scratch words to packet positions.
  Propagate records at the copies. Several midpoints are projected into
  scratch by RTPT, so check those addresses before reconstructing geometry.
  MTC2 for NCLIP alone supplies no depth.
* `Effect_draw_radial_mesh` (3511–3518) constructs screen corners from
  directions, radii and a centre. Keep screen-space effects integer unless
  their intended depth is established. Flat HUD polygons also need classification.
* Direct controls include `Tile_draw` (821, 831) and
  `Mesh_draw_gouraud_quads` (3782–3791). Their SXY stores target packet
  addresses directly. Opcode alone cannot attribute a miss to a particular writer.

## Reproduction

Run the regular PC build's `build/pc/pc_gtetest` for FIFO, lifetime and
full synthetic RAM parity, then add `--bench-record` for two off/on pairs of
500 passes with 1,024 RTPTs and 3,072 stores each. The isolated source-only
pc-gte-unit bundle omits features and runs only its original GTE cases.

The following experiment belongs in one MJS game-data job in a disposable
checkout. It relinks only the probe executable using the existing GPU tap.
Use the Continue log only. The generated card's stage is forced at save and
does not describe what was rendered. Group P1 lines by observed Game_stage
(decimal), keeping requested route separate. Columns after stage are hits,
total polygon vertices submitted before raster culling, then misses in GP0
groups 20, 24, 28, 2C, 30, 34, 38 and 3C hex. Lines and rectangles are excluded.
A missing row gives no sample. These are relocated-card observations, with
boot and transitions included, not evidence of playable spawns.

```bash
set -eo pipefail
make check
make pc
build/pc/pc_gtetest
build/pc/pc_gtetest --bench-record
cat > build/pc/observe.c <<'END'
#include "gpu_soft.h"
#include "runtime.h"
#include "../features/precise/record.h"
#include <stdio.h>
#include <stdlib.h>

extern s8 Game_stage;
static unsigned long hits[31], total[31], misses[31][8];

static void observe(int kind, const u32 *w, u32 count, void *user) {
    (void)user;
    int stage = Game_stage;
    if (stage < 0 || stage > 30 || kind != GPU_SOFT_TAP_GP0_CMD || w[0] >> 29 != 1)
        return;
    unsigned op = w[0] >> 24;
    unsigned stride = 1 + ((op >> 2) & 1) + ((op >> 4) & 1);
    for (unsigned i = 1; i < count; i += stride) {
        PcVertex v;
        total[stage]++;
        if (pc_precise_lookup(w + i, w[i], &v))
            hits[stage]++;
        else
            misses[stage][(op >> 2) & 7]++;
    }
}

void p1_report(void) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < PS1_RAM_SIZE; i++)
        h = (h ^ ps1ram[i]) * 16777619u;
    fprintf(stderr, "\nP1-end stage %d enabled %d hash %08x\n", Game_stage, pc_precise_enabled, h);
    for (int i = 0; i <= 30; i++) {
        if (!total[i]) continue;
        fprintf(stderr, "P1 %d %lu %lu", i, hits[i], total[i]);
        for (int k = 0; k < 8; k++)
            fprintf(stderr, " %lu", misses[i][k]);
        fputc('\n', stderr);
    }
}

void p1_install(void) {
    gpu_soft_reset();
    gpu_soft_install();
    pc_precise_enable(getenv("P1_OFF") == NULL);
    gpu_soft_set_tap(observe, NULL);
}
END
sed -i '/^    pc_hooks_set_frame_limit(frame_limit, on_frames_reached);/a\    extern void p1_install(void); p1_install();' src/pc/game/pc_main.c
sed -i '/^static void on_frames_reached(void) {/a\    extern void p1_report(void); p1_report();' src/pc/game/pc_main.c
cat build/pc/observe.c >> src/pc/game/pc_main.c
ninja -j4 -f build/pc/build.ninja build/pc/pc_game
P1_OFF=1 bash tools/pc/ssweep.sh 0 12000 600
grep -a '^P1-end' build/pc/rt/ss0.log
seq 0 30 | xargs -P4 -n1 bash -eo pipefail -c '
    bash tools/pc/ssweep.sh "$1" 12000 600
    grep -a "^P1" "build/pc/rt/ss$1.log" | sed "s/^/route $1 /"
    grep -aq "^P1 " "build/pc/rt/ss$1.log"
' _
```

## First sample

MJS 261221-192627-63d2e3 at ecf2b1c888 ran the block above. The full
2 MiB FNV-1a hash at the stage 0 frame limit was `3bc4e172` both off and
on. The synthetic fixture also compares every byte. The two benchmark
pairs took 65.37 → 94.66 and 66.15 → 94.59 µs per synthetic frame
(+29.29 and +28.44 µs). This measures projection and stores only.

Each row uses the matching route and observed stage at 12,000 frames.
Repeated startup rows from other routes are excluded. Stage 1 has the
same counts during other routes' startup, so its sample alone tells us
little about gameplay. Routes 10 and 17 reached the named stage at exit
but emitted polygons only under stages 0 and 1.

| Stage | Address and word hits | Submitted vertices | Miss groups (hex) |
| ---: | ---: | ---: | --- |
| 0 | 8015699 | 12602475 | 24 28 2C 38 |
| 1 | 0 | 3301269 | 24 2C 38 |
| 2 | 3499478 | 3500102 | 2C |
| 3 | 8940969 | 25877037 | 24 28 2C 38 |
| 4 | 3567213 | 3845533 | 2C |
| 5 | 3470542 | 3471166 | 2C |
| 6 | 2042712 | 24589452 | 24 2C |
| 7 | 3504001 | 3866285 | 2C |
| 8 | 3553924 | 3831204 | 2C |
| 9 | 3484379 | 4147931 | 28 2C 38 |
| 10 | — | 0 | no sample |
| 11 | 3512021 | 3875137 | 2C |
| 12 | 3569261 | 3847741 | 2C |
| 13 | 3565168 | 3843328 | 2C |
| 14 | 3517512 | 3933372 | 28 2C 38 |
| 15 | 3569772 | 3848292 | 2C |
| 16 | 3574886 | 3853806 | 2C |
| 17 | — | 0 | no sample |
| 18 | 9083046 | 17454802 | 24 2C |
| 19 | 3479932 | 3895072 | 28 2C 38 |
| 20 | 6644394 | 7143942 | 28 2C 38 |
| 21 | 13441574 | 13721094 | 2C |
| 22 | 3574375 | 3853255 | 2C |
| 23 | 3479431 | 3839167 | 2C |
| 24 | 3575397 | 3854357 | 2C |
| 25 | 3543696 | 3820176 | 2C |
| 26 | 3469889 | 3939021 | 28 2C 38 |
| 27 | 5049616 | 8006438 | 24 2C |
| 28 | 3572842 | 3851602 | 2C |
| 29 | 8926264 | 15848418 | 24 28 2C 38 |
| 30 | 3572842 | 3851602 | 2C |

For P5, start with stage 6. Its 4,189,644 missed triangle vertices
(24) and 18,357,096 missed quad vertices (2C) make it a useful place
to measure propagation through the textured split writers listed above.
The tap sees the final packet only. Confirm attribution with counters at
the copy sites before assigning a fraction of misses to any one writer.
