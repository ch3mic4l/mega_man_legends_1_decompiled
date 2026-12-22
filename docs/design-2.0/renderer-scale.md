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
  and, if textured, one texel per pixel on each axis. Either flip is allowed.
  Sample nearest at the integer pixel, including the entire final block.
  Preserve native dither phase and use the native triangle's row span even
  when a subpixel lies across the diagonal. Blend against the covered
  destination sample, which can vary over a 3D background.
* Other polygons use display-resolution edges. Shared vertices use identical
  coordinates and the rasterizer's top-left rule assigns a shared edge once.
  `gpu_vk_filter_3d(1)` enables developer filtering for this target alone.
  Four taps go through the texture window and palette. The base texel decides
  coverage and bit 15. Transparent neighbours contribute the base colour.
  Filtering and scaled 3D dithering default off.

These are geometry tags. Stretched and gradient menu quads and sprites made
of separate triangles can take the 3D path. A face-on surface satisfying
the sprite test or a line in the world can take the 2D path. Packet length
does not identify an object's purpose.

## Reproduction

Run `bash tools/pc/vk_scale.sh` in a four-CPU MJS game-data job after
`make check`. It uses the pinned CPU driver. The N = 1 comparison harness
scores individual commands. The V9 capture replay does no repair between
commands and requires whole native VRAM equality with the first replay.
For flat random triangles the independent bound is zero wrong samples
including edges and zero wrong integer samples after taking (Nx, Ny).
This bound excludes filtered and interpolated colours.

Timing is elapsed replay through full native readback divided by four
passes, including the initial snapshot upload. Use ratios on the same
driver run. Allocation bytes count renderer Vulkan memory allocations,
excluding driver overhead and host arrays. The dimension ceiling is the
smaller of the image, framebuffer and viewport width limits divided by 1024
and the corresponding height limits divided by 512, rounded down. The API
also caps N at 8. Allocation can still fail below the dimension ceiling.

The two private PNGs in the job's vkscale20a output show N = 1 enlarged
fourfold on the left and N = 4 on the right. Keep them out of version control.
