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
  SWC2. N2 adds the camera and pass history below. Object keys still need part or joint,
  allocation generation and object load hooks. Equal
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

## Writer inventory before P5

Source inventory at 1da2d2a37b. Follow stores of SXY0–SXYP (registers
12–15, including grouped stores) and copies of projected scratch XY words
in src/main and src/ovl to polygon coordinate fields. Count each function
once across loops and build arms. Exclude projections used only for tests
or sorting. This reading identifies 22 functions below, including direct
controls. Line numbers refer to src/main/world_draw.c unless qualified.
Screen-only writers are counted separately in the three samples below.

| Writer and site | What reaches the packet | Record available at construction |
| --- | --- | --- |
| `Tile_split_quad` 1311–14, 1340–42 | Indexed CPU copies | Yes for matching scratch words, including RTPT results at 1276, 1297–98 |
| `Model_split_quad` 2184–87 and triangle loop | Indexed CPU copies | Same test, projections at 2149, 2170–71 |
| `Model_split_quad_copy` 3084–87 and triangle loop | Indexed CPU copies | Same test, projections at 3049, 3070–71 |
| `Model_draw_block_bounded` 4026–33, 4063–72 | Reload, NCLIP, SWC2, fourth by CPU | Yes, scratch +0x100 table filled at 4007 |
| `Model_draw_jointed_block` 4286–93, 4319–27 | Same path per joint | Yes, scratch +0x100 table filled at 4267 |
| `Model_block_draw` actor_math.c:110–119, 138–148 | LWC2 reload, same stores | Yes, scratch +0x100 table filled at 86–88 |
| `Effect_draw_queued_sprites` model_tables.c:309–314, 430–435 | Direct corners 0 and 3, mixed X and Y for 1 and 2 | Two source projections only. Neither mixed corner has its own record |
| `Effect_draw_queued_squares` model_tables.c:552–557 | Same splice into z and radius fields | Same two-source limitation |
| `Model_draw_billboard` 4552–56 | Direct 0 and 1, extrapolated 2 and 3 | Three input records in screen, none for the extrapolated points |

For split polygons MTC2 prepares the clip test and the CPU copies the
coordinates. In the three block drawers the reloaded registers themselves
reach the packet. LWC2 also goes through pc_gte_mtc2. Each reload clears
the FIFO slot in pc_hook_precise_write, so the following SWC2 invalidates
the packet record even though the scratch record survives. Copy the record
from the indexed address while building the packet, including corner 3.
Require a live address and matching word before scratch reuse. A splice
or extrapolation needs a construction rule of its own.

The other 13 store projections directly. They need no scratch handoff.

* `Tile_draw` (821), `Tile_draw_subdivided` (1078) and
  `Model_draw_entry_mode0` through `Model_draw_entry_mode3` (1942, 2459,
  2789, 3337) also write scratch for subsequent splits where applicable.
* `Mesh_draw_gouraud_tris` (3728), `Mesh_draw_gouraud_quads` (3782),
  `Mesh_draw_textured` (4726), `Mesh_draw_colour_attributes` (4907),
  `Mesh_draw_indexed_colours` (5077), `Mesh_draw_sequential_colours`
  (5259) and `Shadow_draw_queued_quad` (shadow.c:255–262).

Screen-space polygons have no projected record to copy. Keep their integer
coordinates. Examples include `Effect_draw_radial_mesh` (3511–18, centre
and radii), src/ovl/st01/title_screen.c (`St01_draw_title_strip`, 370–399),
src/main/start_menu.c (`Start_bar_draw` and `Start_buster_bar_draw`, 1504,
1564), src/main/game_states.c (`Screen_curtain_draw`, 1023, 1068, flat
28) and src/main/collide_moji_hud.c (`Moji_draw_window_background`, 8043
onward, gradient 38 and flat 28). A scratch packet cursor is only an
allocation address. Stage 1's zero hits do not establish that all its
polygons are 2D.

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

## First sample before P5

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

P2's lookup counted the same routes again in the regular build (MJS
261222-125003-6e8863 at 5df4144e96): all 31 rows are equal to this table.
`tools/pc/precise_check.py stages` parses this table and the one in "Continue
sweep after P5", so keep both headings and both tables' columns. The classes per polygon, the side table and the
share P5 should reach are in [precise-lookup.md](precise-lookup.md).

## Last writer at submission before P5

In a disposable build at 23adf9ac7e (MJS 261222-000006-fbaf3f), tag each
aligned word touched by a game store with the caller PC minus one. Use GCC
kernel-address store callbacks for main and overlays (call threshold zero,
stack and read instrumentation off, sibling calls off), plus an explicit
four-byte tag in pc_gte_swc2. At the tap count by last site, stage, lookup
result and opcode. Resolve the outer frame with `addr2line -ife` to charge
inline half-word stores to their drawer. Repeat the Continue runs above
with `ssweep.sh STAGE 12000 600`, retaining only the matching observed stage.
This measures the last store touching XY, even if it wrote just one half.

Each cell gives **misses / hits**. Divide each side by the corresponding
column total for its exact share. A dash means zero of both. All other
writers in the inventory had zero in all three samples, including both
splices, the billboard, the other two block drawers and the other two
splitters. No vertices were unattributed. The eight screen-only writers
start at Hud_draw_sprite and have no projection record.

| Writer | Stage 1 | Stage 6 | Stage 0 |
| --- | ---: | ---: | ---: |
| Model_draw_jointed_block | 1305673 / 0 | 5099832 / 0 | 1754125 / 0 |
| Model_split_quad | — | 17446428 / 931032 | 2097063 / 117657 |
| Model_draw_entry_mode1 | — | 0 / 1056096 | — |
| Model_draw_entry_mode2 | — | — | 0 / 2602296 |
| Shadow_draw_queued_quad | — | 0 / 55584 | 0 / 249092 |
| Mesh_draw_gouraud_quads | — | — | 0 / 2002332 |
| Mesh_draw_gouraud_tris | — | — | 0 / 1327914 |
| Mesh_draw_textured | — | — | 0 / 442944 |
| Tile_draw | — | — | 0 / 1010466 |
| Tile_draw_subdivided | — | — | 0 / 262998 |
| Hud_draw_sprite (collide_moji_hud.c) | 480 / 0 | 480 / 0 | 359892 / 0 |
| Map_draw_marker_frame (collide_moji_hud.c) | — | — | 27684 / 0 |
| Map_view_draw_cells (collide_moji_hud.c) | — | — | 276840 / 0 |
| Moji_draw_window_background (collide_moji_hud.c) | — | — | 56520 / 0 |
| St01_draw_title_strip (title_screen.c) | 1984152 / 0 | — | — |
| Title_draw_backdrop (title_backdrop.c) | 7940 / 0 | — | 8140 / 0 |
| Title_draw_lower_quads (title_menu_draw.c) | 3024 / 0 | — | — |
| Title_menu_tabs_draw (title_menu_draw.c) | — | — | 6512 / 0 |
| **Total** | 3301269 / 0 | 22546740 / 2042712 | 4586776 / 8015699 |

For P5 start with Model_split_quad. In stage 6 it accounts for 3,480,948
missed triangle vertices and 13,965,480 missed quad vertices. All 931,032
of its hits are at 2184 (first quad corner). Address and word equality
cannot prove provenance after a CPU copy, so refresh that corner too.
Next handle Model_draw_jointed_block (708,696 triangle and 4,391,136 quad
misses). It also accounts for over a third of stage 1 misses. Leave the
remaining 480 stage 6 HUD vertices at integer precision.

## N2 draw history

The test driver in `tests/pc_interp_history.c` enables history before the first
pass. At the next frame hook it finishes the preceding pass, compares it with
its predecessor, then calls `pc_history_begin` to reuse the older buffer.
The P1 address index survives until the ordering table bank flips. Neither the
normal game nor the renderer enables this driver.

Each pass holds 32,768 projections and 4,096 transform entries (4,669,552 bytes
in all on the tested 64-bit build, 9,339,104 for two passes, plus P1's separate
address index). The FIFO carries the signed input and one-based projection
and transform numbers. Consecutive projections reuse an entry when R, T, H,
OFX, OFY, scale form and projection format agree. A full table increments
`lost` and leaves both numbers zero. Failure to index a valid store increments
`store_misses`. Never subtract one from a zero number.

`Scene_draw_step` and `Scene_view_draw` capture the scratchpad view and scale
before per-object work. A second view disqualifies the pair. Tile and map
hooks identify the source face, corner and world point independently of the
projected screen position. These tags let the replay probe compare stored
corners across moving views. A store alone does not establish visibility.
Without a corresponding prior projection the driver accepts only a uniform
prior lens. Unknown forms freeze unless the caller supplies the form.
Read `PcHistoryResult.reason` first, then the resolver's reason and pass
verdict. Keep the current packet coordinates on any miss. There are no
object keys or intermediate draws in this step.

## P5 packet records

All six indexed writers above now refresh every copied XY, including the
first quad word. The hook follows the store. It requires a live source
record and equality of the saved, current source and packet words. A miss
invalidates the destination even if it held the same packed value.

For sprites and squares the diagonal endpoints A and B share view depth.
Corners 1 and 2 use (Bx, Ay) and (Ax, By) in screen and view space, retaining
the Y source's depth. Unequal depths give no record. Quantizing each axis
independently (floor then saturate to −1024…1023) commutes with the splice.
For billboards the inputs share depth too (world_draw.c, corner[0..2].vz).
Reflect 1 into 2 and 0 into 3 about centre C, applying 2C − A to each
screen and view component, including Z. Validate against 2Q(C) − Q(A)
per signed half, where Q is the game's quantizer. Without saturation the
exact result minus that integer is in (−1, 2) pixels, so flooring the
exact reflection differs by at most one. With clipping add twice the
centre's signed clipping loss minus the endpoint's loss to that residual.
Each packed result is within −3071…3070. Preserve the game's word even
when it differs from the exact position. The half-pixel gtetest checks
both splices and both reflections, including negative inputs.

The overlay call census (tools/pc/overlay_draw_sites.py, GTE tokens
independently counted against parsed calls) finds nine functions in six
files. All project for tile shading and write no polygon XY. No hook there.

| File under src/ovl | Functions and first GTE lines |
| --- | --- |
| st00/ruin_objects.c | Stg_tile_trigger_update 815 |
| st09/tile_triggers_and_shootables.c | Stg_tile_trigger_update 603, St09_obj_squash_run_E5CC 1061, Stg_obj_squash_run 1416 |
| st0e/switches_and_objects.c | Stg_obj_squash_run 2085 |
| st13/objects_and_actors.c | Stg_obj_squash_run 2039 |
| st14/stage_objects.c | Stg_obj_squash_run 1881 |
| st1a/quad_actors_shutters.c | Stg_obj_squash_run 924, MainGate_shade_tile_companion 1817 |

### Real writer checks

Before the replay, the disposable probe runs the three game functions with
the recorder enabled (seed 0x51ce1234, 512 quads each). An identity camera,
power-of-two depths and fractional screen offsets give exact projections
without consulting the GTE divider. Each lookup must match the signed
corner offsets in view space, depth and screen position. For billboards
the test rotates the two basis vectors, with and without scaling, and checks
the reflected packet halves and the open residual interval above. In MJS
261222-144313-b7c8f7, 499 reflected axes differed after flooring with zero
net clipping correction. Suppressing either splice or using endpoint 1 as
the billboard centre caused a lookup miss on the first packet.

The same job counted function entries and completed quads at the final XY
stores across all 31 Continue processes, including startup and excluding
card generation and seeded tests. These are writer counts before submission.

| Function | Calls | Completed quads |
| --- | ---: | ---: |
| Effect_draw_queued_sprites | 291346 | 0 |
| Effect_draw_queued_squares | 0 | 0 |
| Model_draw_billboard | 307067 | 172691 |

Only route 3 emitted billboard quads. Route 14 made 6931 calls without
emitting one. Routes 10 and 17 had no matching-stage polygon rows. The
sweep announces each missing sample and fails if either gains a row.

### Continue sweep after P5

MJS 261222-123507-a4c241 at 7864b7948f. In a disposable game-data
checkout run `make check && .venv/bin/python tools/pc/overlay_draw_sites.py && bash tools/pc/precise_sweep.sh`.
Use the same matching-route filter as above. The shadow table retains
the last SWC2 word and generation separately to reconstruct P1 hits.
All 29 sampled denominators and before counts reproduce the first sample.
The other two routes had no matching polygon submissions. The probe checks
all submissions including startup against projection IDs propagated from
the actual assignment or packed face indices. A splice inherits its Y ID,
a reflection its opposite endpoint ID. The synthetic tests check arithmetic
separately. The deliberately swapped first pair failed at stage 1 (159
expected, 127 observed). Route 0 off and on at frame 12000 agreed on RAM
(3bc4e172), GP0 (f5ceae5a) and VRAM (1b5da683).

Hit shares are exact fractions over the submitted column. Miss counts
are in hex opcode order 24 / 28 / 2C / 38. Groups 20, 30, 34 and 3C
were zero throughout. An equals sign repeats the preceding result.

| Stage | Submitted | Before hits | After hits | Before misses | After misses |
| ---: | ---: | ---: | ---: | --- | --- |
| 0 | 12602475 | 8015699 | 11866887 | 986085/48152/3483919/68620 | 0/48152/618816/68620 |
| 1 | 3301269 | 0 | 1305673 | 104421/0/3193672/3176 | 0/0/1992420/3176 |
| 2 | 3500102 | 3499478 | = | 0/0/624/0 | = |
| 3 | 25877037 | 8940969 | 25626421 | 3631731/8432/13279041/16864 | 0/8432/225320/16864 |
| 4 | 3845533 | 3567213 | = | 0/0/278320/0 | = |
| 5 | 3471166 | 3470542 | = | 0/0/624/0 | = |
| 6 | 24589452 | 2042712 | 24588972 | 4189644/0/18357096/0 | 0/0/480/0 |
| 7 | 3866285 | 3504001 | = | 0/0/362284/0 | = |
| 8 | 3831204 | 3553924 | = | 0/0/277280/0 | = |
| 9 | 4147931 | 3484379 | = | 0/27648/608256/27648 | = |
| 10 | 0 | — | — | no sample | — |
| 11 | 3875137 | 3512021 | = | 0/0/363116/0 | = |
| 12 | 3847741 | 3569261 | = | 0/0/278480/0 | = |
| 13 | 3843328 | 3565168 | = | 0/0/278160/0 | = |
| 14 | 3933372 | 3517512 | = | 0/27724/360412/27724 | = |
| 15 | 3848292 | 3569772 | = | 0/0/278520/0 | = |
| 16 | 3853806 | 3574886 | = | 0/0/278920/0 | = |
| 17 | 0 | — | — | no sample | — |
| 18 | 17454802 | 9083046 | 17177082 | 1922268/0/6449488/0 | 0/0/277720/0 |
| 19 | 3895072 | 3479932 | = | 0/27676/359788/27676 | = |
| 20 | 7143942 | 6644394 | 6729942 | 0/27600/444348/27600 | 0/27600/358800/27600 |
| 21 | 13721094 | 13441574 | = | 0/0/279520/0 | = |
| 22 | 3853255 | 3574375 | = | 0/0/278880/0 | = |
| 23 | 3839167 | 3479431 | = | 0/0/359736/0 | = |
| 24 | 3854357 | 3575397 | = | 0/0/278960/0 | = |
| 25 | 3820176 | 3543696 | = | 0/0/276480/0 | = |
| 26 | 3939021 | 3469889 | = | 0/27596/413940/27596 | = |
| 27 | 8006438 | 5049616 | 7646338 | 519342/0/2437480/0 | 0/0/360100/0 |
| 28 | 3851602 | 3572842 | = | 0/0/278760/0 | = |
| 29 | 15848418 | 8926264 | 15476818 | 1039764/3712/5871254/7424 | 0/3712/360464/7424 |
| 30 | 3851602 | 3572842 | = | 0/0/278760/0 | = |

All remaining last stores resolve to eight 2D drawers. Each uses screen
coordinates without vertex projections. The breakdown below assigns every
miss, including groups under 1 percent.

* Stage 0 and 1 retain exactly the screen-only rows of the earlier writer
  table, from Hud_draw_sprite down. The title strip alone accounts for
  1,984,152 stage 1 misses. Stage 6 retains only Hud_draw_sprite.
* Stages 3 and 29 have Moji_draw_window_background for 28 and 38.
* Stages 9, 14, 19, 20 and 26 have Map_draw_marker_frame for 28 and
  Map_view_draw_cells for 38. Map_view_draw_cells also supplies 248832
  group 2C misses on 9 and 55192 on 26.
* All remaining 2C misses outside stages 0 and 1 are Hud_draw_sprite.
