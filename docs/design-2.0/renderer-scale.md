# Internal Vulkan scale (V9)

The caller supplies an integer N from 1 through 8. This stage adds no game
option. The sink supplies command words and no ordering-table depth.
`gpu_vk_read_display` addresses physical samples in the 1024N by 512N
colour target. Its rectangle must fit, and large reads use stripes.
`gpu_vk_read_vram` addresses 1024 by 512 words at every scale.

## What survives a transfer

At N = 1 the target is VRAM. Above 1 the former transfer staging image
also has a framebuffer. Each batch draws the same vertices there at N = 1
with native coverage, interpolation, pair and span rules, mask, blend and
dither. Each target tests its own old destination. Both sample native texture
and palette words from the last synchronized snapshot. Dirty regions and
ordering are shared. This costs a second draw and a native snapshot.

There is **no reduction from display samples** for reads. A centre sample
can land across an edge. Even sample (Nx, Ny) can differ in UV rounding or
dither. A glyph drawn into VRAM and used later as a texture, a GPUREAD and
a copy all see the native draw. Transfers operate in words. Each written
word replaces its display block by nearest replication, so copying rendered
3D loses subpixel detail at the destination. Mask-protected destinations
retain their display samples. The native guarantee is equality with Vulkan
at N = 1. Comparison to the software GPU follows the existing exact and
interpolated classes in [the renderer plan](renderer-plan.md).

## Tags

* Rectangles and line pixels are 2D. A polygon is 2D only for a nonempty
  axis-aligned quad with opposite corners 0 and 3, uniform vertex colour
  and any UV mapping. Either flip and either axis order are allowed.
  Sample nearest at the integer pixel, including the entire final block.
  Preserve native dither phase and use the native triangle's row span even
  when a subpixel lies across the diagonal. Blend against the covered
  destination sample, which can vary over a 3D background.
* Other polygons use display-resolution edges. Shared vertices use identical
  coordinates and the rasterizer's top-left rule assigns a shared edge once.
  Nearest sampling rounds to the nearest texel centre at every scale.
  `gpu_vk_filter_3d(1)` enables developer filtering for this target alone.
  Four taps go through the texture window and palette. The base texel decides
  coverage and bit 15. Transparent neighbours contribute the base colour.
  Filtering and scaled 3D dithering default off.

`sprite_quad` is the single decision point for polygons. Until P2 supplies
projected-corner information, an exactly face-on flat world rectangle keeps
the original pixels for that moment. World lines also keep native pixels.
Separate triangles and gradients use the 3D path.

The two triangles share edge 1–2. The shader evaluates the UVs at the
integer pixel using all four corners, even when the physical sample lies
on the other triangle. At N > 1 each component rounds to the floor of
(2 × weighted sum + area) / (2 × area) in integers. For a negative
numerator, divide its one's complement and complement the quotient.
An exact half goes to the higher texel even when a flipped rectangle
crosses zero. The native pass still interpolates and its ties depend on
the driver.

### Screen-space draw sites

Search the C files under `src/main` and `src/ovl` for the POLY_F4,
FT4, G4 and GT4 types and setters, setXY4, setUV4, packed 28–2F
and 38–3F commands with colour 808080, and those opcode bytes in
setcode and code assignments. Grouping by file and enclosing function
gave 253 candidate groups including comments and packet declarations.
Follow the corner writes and ordering-table links. The table groups
the screen draws by picture. A record that only initializes an actor's
texture or colour is counted at the draw routine that supplies its XY.
The search covers those source forms, so a new raw packet writer with
another packed colour needs a separate inspection.

| Site under src/main unless marked ovl | Picture | Result at N |
| --- | --- | --- |
| title_menu_draw.c, Title_draw_lower_quads | Lower title strip and copyright at (32,208), width 256 with U ending at 255 | Native blocks including the last column |
| title_menu_draw.c, Title_menu_tabs_draw | Textured tabs and black translucent backing | Native grid, backing blends over each sample |
| collide_moji_hud.c, Hud_draw_sprite and Hud_draw_sprite_coloured | Life and stage gauges, including fill, tip and track with size overrides | Native blocks even when only the on-screen size changes |
| collide_moji_hud.c, Moji_build_window_prims and Moji_draw_window_background | Dialogue and choice panels | Flat rectangles keep native pixels. Bevels with sloping edges and gradient bands shade at N. Glyph sprites keep native pixels |
| collide_moji_hud.c, Map_view_draw_cells | Visited cells stretch six texels to the current zoom. Player marker turns | Native cells, rotated marker uses the 3D grid |
| collide_moji_hud.c, Map_draw_marker_frame and Map_backdrop_draw | Grey backing and two gradient bands | Native backing, finer gradients |
| start_menu.c, Start_bar_draw and Start_buster_bar_draw | START bars and end caps, including a single stretched texel | Native blocks at every width |
| title_backdrop.c, Title_draw_backdrop | Title image, mirrored side panels and shading | Native image and sides, gradients at N |
| ovl/st01/title_screen.c, St01_draw_title_strip | Scrolling title picture, one row with constant V | Native row replicated N times |
| ovl/st02/flight_motion.c, Stg_glow_draw | Up to ten upright glow quads scaled about (160,120) | Native blocks, blended over the destination samples |
| ovl/st02/flight_motion.c, Stg_burst_draw | Flat 2Eh burst centred on the supplied screen position | Native blocks across the full texture column |
| island_map_debug.c, Island_map_draw and Island_map_marker_draw | Island picture and location marker | Both native |
| collide_moji_hud.c, Moji_draw_card_mode_background and Moji_sub_0A_frame_flash | Card dialogue and flashing frame | Same window rules as dialogue |
| game_states.c, Game_over_draw and Screen_curtain_draw | Game over picture and shutter bars | Native blocks |
| cd_loader.c, Load_screen_quads_init and Load_screen_spin_step | Loading picture in ten tiles | Native while rectangular, edges at N while turning |
| cd_loader.c, Load_screen_expand_ring, Load_screen_close_ring and Load_screen_bands_close | Ring segments and shaded closing bands | Slopes and gradients at N |
| ovl/support/support_screen.c, Support_draw_weapon_list and Support_draw_weapon_gauge | Weapon rows, gauge fill, highlighted and full boxes | Native at every length and scroll offset |
| ovl/st1e/sprite_scroll_textures.c, Stg_draw_scroll_sprite | Scrolling strips, 15 texture rows across 16 pixels | Native in all three alignments |
| ovl/st0e/ruins_actors.c, St0e_init_cardon_interaction_prompt and ovl/st17/point_actors_shots.c, St17_step_screen_flash_frames | Prompt and flash sprite records | Native when emitted as flat rectangles, projected slopes at N |
| world_draw.c, Model_draw_billboard and the model block and tile writers | Actor, shot, particle and world faces positioned by projection | Native for the accidental flat rectangles described above, otherwise at N |

## Reproduction

Run `bash tools/pc/vk_scale.sh` in a four-CPU MJS game-data job after
`make check`. It uses the pinned CPU driver. The N = 1 comparison harness
scores individual commands. The V9 capture replay does no repair between
commands and requires whole native VRAM equality with the first replay.
For the same command stream at every N, native words must match 1x.
For display reduction take (Nx, Ny). Flat random triangles allow zero
wrong samples including edges. The seeded textured and Gouraud twins
allow one step per 5-bit channel and no mask difference. The texture
ramp changes by one step per axis, so landing on the opposite side of
a rounding tie moves either channel by at most one. The gradient has no dither or pair
rule and only a rounding boundary can change its quantized value.

For captures require exact display equality at 1x. At larger scales
items, parts and options must still match at every (Nx, Ny). Check every
subpixel against the native word inside the Special Items heading
([108,208) × [30,48)), clear of the gradient frame. The synthetic
4-bit and 8-bit sprites and stretched 2Eh cell also require every sample
to match, including bit 15 and the lone pixel of an odd span.

For the other six captures, count a miss when no pixel in the clipped
3 by 3 neighbourhood agrees within one step per channel with the same
mask. This allows an edge shift and dither. The nine 320 by 240 captures
at 1–8x on lavapipe (261222-131207-fcd822) peaked at 13 misses. Allow
64 per picture to leave 51 for driver variation in interpolation and
blends. This is a regression limit. Full native VRAM must match exactly.

Also search in reverse for each native word in the enlarged grid using
that same neighbourhood and tolerance. Missing strokes can leave ordinary
window colours that pass the forward test. Allow at most nine reverse
misses, the peak measured on lavapipe only (`talk`, N = 7;
261222-153824-09faf5); a red reverse count on a hardware GPU calls for a
measurement there first, not for a higher limit. At scales 1 through 8
the counts were 0/0/7/0/4/6/9/0 for talk, 0/0/5/0/3/5/8/0 for shop,
0/0/1/0/2/1/0/0 for stage, one at 7x for street and zero elsewhere. In
street every sample at x 12–27 and y 150–179 inclusive must match the
opaque gauge body exactly. At 4x remove letters with nearby window
ground and the gauge with wall and floor colours on separate copies.
Count ink from native red above five and gauge pixels by a channel
difference above two from the corresponding background (the bar check
also excludes pixels within two of that wall/floor background).

Timing is the median of three replays for title and stage. Each measures
through full native readback divided by four passes, including the initial
snapshot upload and excluding display comparison. Use ratios on the same
driver run. Allocation bytes count renderer Vulkan memory allocations,
excluding driver overhead and host arrays. The dimension ceiling is the
smaller of the image, framebuffer and viewport width limits divided by 1024
and the corresponding height limits divided by 512, rounded down. The API
also caps N at 8. Allocation can still fail below the dimension ceiling.

The private PNGs in the job's vkscale20afix1 output show N = 1 enlarged
fourfold on the left and N = 4 on the right. The stage sheet enlarges
the sky again below the pair. Keep these files out of version control.

The thin dark strokes in the stage sky come from overlapping translucent
geometry in the command stream. At native row 50, three narrow 26h
triangles overlap 2Eh quads near columns 18, 161 and 217. Removing those
triangles from a diagnostic replay lightened the strokes at both scales.
The native grid hits these strips intermittently. The denser grid covers
more of their length, making the same double blend more visible. Suppressing
the second blend would also suppress intentional transparent layers.
Recheck the edges with projected positions in P3, after P2 can identify
the source corners.
