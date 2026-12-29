## Software GPU

`src/pc/gpu/gpu_soft.{c,h}` (in `libpcrt.a`, not game-facing): a 1024×512 16-bit VRAM (native memory, not in `ps1ram`), the
GP0 command decoder, the GP1 state and a software rasterizer. **Rounds 1 and 2 of task 5** (this section and the next two);
round 3a ("Comparing with PCSX-Redux", now `docs/pc-redux.md`) compares VRAM with PCSX-Redux on synthetic scenes, and task pcfid applies the user's
"hybrid" ruling of 2026-10-02 to the result (`docs/pc-redux.md`, "What was applied"). Written from psx-spx (the GPU pages: rendering attributes,
polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register, versions,
texture caching, and the CDROM file formats page for the TIM layout); psx-spx gives no rasterizer arithmetic, so where it is
silent `gpu_soft` copies the behaviour PCSX-Redux was measured to have (the R items of `docs/pc-redux.md`, "What Redux does", marked **R4, R6, R9, R10, R14, R15** in the code and the
choices), and where Redux contradicts psx-spx it keeps psx-spx. The GPU modelled is the late retail one (GP1(10h)
index 7 reads 2) with 1 MB VRAM.

**API** (`gpu_soft.h`): `gpu_soft_gp0(words, count)` decodes and executes the commands in a word stream (several per call;
returns the number executed); `gpu_soft_gp1(word)`; `gpu_soft_status()` (GPUSTAT), `gpu_soft_gpuread()`;
`gpu_soft_vram()` (`const u16 *`, row-major, bit 15 the mask bit), `gpu_soft_vram_hash()` (FNV-1a 32 over the 1 MiB as
little-endian bytes: the number to compare with another renderer), `gpu_soft_read_vram(x, y, w, h, out)` (the GP0(C0h)
read as a call); `gpu_soft_display()` (GP1 05h..08h/03h/04h/02h state, for a future presenter); `gpu_soft_stats()` /
`_stats_reset()`; `gpu_soft_reset()`; `gpu_soft_sink` (a `GpuPrimSink` feeding `gpu_soft_gp0`) and `gpu_soft_install()`
(`gpu_set_prim_sink(gpu_soft_sink, NULL)`: `DrawOTag` then renders). Nothing is presented yet.

**Decoder.** Every GP0 command has its psx-spx length (polygons by shading/quad/texture, lines and polylines, rectangles,
the three transfers, fill, E1h..E6h, the NOPs and the one-word unknowns). A polyline ends at a word with
`(w & F000F000h) == 50005000h`, looked for from the third vertex on (in a shaded one in place of the colour word). Textured
polygons and rectangles are decoded to their exact length and counted in `textured` as well as in `polygons`/`rects`. A command whose words run past the end of the call is counted in
`overrun` and the rest of the call is skipped: nothing is read past the buffer. The data phase of GP0(A0h) may continue in
later calls (and in a call that then goes on with commands); GP1(01h) cancels it. A GP0(C0h) read is delivered through
`gpu_soft_gpuread` (two pixels a word, low first) with GPUSTAT bit 27.

**Tracked GPUSTAT bits:** 0..10 (E1h), 11/12 (E6h), 13 (1 while interlace is off), 15, 16..22, 23 (GP1 08h/03h), 24 (the
GP0(1Fh) IRQ flag, GP1(02h) clears), 25 (DREQ from the DMA direction), 26 and 28 (always ready), 27 (read pending),
29..30 (direction). Not tracked: 14, 31. A fresh GP1(00h) reads 14802000h. GP1(10h) returns the v2 values (texture
window, draw area, offset, 2 for index 7, 0 for 8); a GPU-info read of anything else keeps the latch.

**Drawing.** Monochrome and Gouraud triangles/quads, lines/polylines, rectangles (variable, 1×1, 8×8, 16×16); vertices
are 11-bit signed plus the drawing offset (the sum of a polygon or line vertex wrapped to 11 bits, R14; a rectangle's is not); the draw area is inclusive; the primitive's size limit (an edge beyond 1023
horizontally or 511 vertically is not drawn, counted in `dropped_size`); semi-transparency (the four ABR modes on 5-bit
channels); the mask bit (set while drawing, check before writing, for the drawing commands and both copies); ordered
dithering with psx-spx's matrix (Gouraud polygons, modulated textured polygons and all lines; flat polygons, raw textured
polygons and every rectangle are not dithered); 24-bit
to 15-bit by `>> 3` after the dither. The fill ignores area, offset and mask (x rounded down to a multiple of 16, the
width up to one; width and height are masked first (`& 3FFh`, `& 1FFh`), so a width of 400h or 0 and a height of 200h or 0 draw nothing); the transfers wrap at the VRAM edges without carry.

**Choices where psx-spx is silent or ambiguous** (each is a `CHOICE` comment in `gpu_soft.c`; 2, 3, 7 and 11 were the round-1/2 choices
and are superseded by the measured rules R9, R6, R4 and R9, noted in each item):
1. Triangle sampling: a pixel at its integer position; drawn when inside or on a top or left edge, never on a bottom or
   right edge (so the two triangles of a quad cover the shared diagonal exactly once). Edge functions in 64 bits.
2. Interpolation (**superseded by R9**, task pcfid): was exact barycentric integers, round-half-up
   (`floor((2 * sum + area) / (2 * area))`). Now the 16.16 fixed-point stepping of R9 (gradient truncated towards zero, +0.5,
   from the first vertex); a flat colour is still exact. R10 adds the colour pairs of an undithered textured Gouraud polygon.
   Task r9rule1 replaced that fit with Redux's exact rule (x gradient from the row through the middle vertex, rows started on
   the left edge; `docs/pc-redux.md`, R9).
3. Lines (**superseded by R6**, task pcfid): was a DDA along the major axis with round-half-up minor coordinate and colours.
   Now R6's geometry (drawn from the left vertex, the x-major/y-major formulas) and Gouraud colours; both end pixels are still
   drawn (psx-spx), a line of two equal vertices is one pixel in the first colour, lines are still dithered (psx-spx; Redux does not, R7).
4. The draw area's right/bottom coordinates are inclusive.
5. A quad is the triangles 0,1,2 and 1,2,3; vertices 0 and 3 are never compared. **Superseded in part by task gpuquad1:**
   an oversize edge in either triangle leaves the whole quad undrawn (psx-spx: the polygon is not rendered; Redux agrees,
   scene `quad-oversize`); only the 0-3 pair stays a CHOICE (`docs/pc-redux.md`, "Oversize quads").
6. B/2+F/2 is `(B+F) >> 1` (one rounding), F/4 is `F >> 2`.
7. VRAM→VRAM copy (**superseded by R4**, task pcfid): was read-all-first, direction-independent. Now forward, row by row and pixel
   by pixel, reading the live VRAM, so an overlapping copy smears.
8. The size fields of the rectangles and copies are masked as psx-spx says (`& 3FFh`, `& 1FFh`), a masked 0 is the
   maximum for the copies and nothing for the rectangles. (Round 3a: Redux draws nothing for a 0 size; for a copy of width 1025 or height 513 it moves 1024 columns or 512 rows (R5).)
9. Interlace field bit 13 is not tracked with interlace on; GP1(09h) (VRAM size) is ignored (1 MB).
10. Draw to display area (GP0(E1h) bit 10, DFE) is stored and shown in GPUSTAT bit 10, but there is no display-area write
    protection: drawing inside the displayed region writes the same pixels with DFE clear or set. psx-spx's DFE definition
    describes a prohibition while its draw-to-display page questions the hardware behaviour; the round-3 comparison with
    PCSX-Redux decides (round 3a: `draw-to-display` matches, Redux has no protection either). Implementing a protection is not
   wanted. Pinned by `test_draw_to_display`.

**Textures (round 2).** Textured triangles and quads (flat-modulated, Gouraud-modulated, raw) and rectangles (variable,
1×1, 8×8, 16×16), from psx-spx's "Texture Bitmaps", "TPage Attribute", "Clut Attribute", "GP0(E1h)/(E2h)", "Render Polygon
Commands", "Render Rectangle Commands" and the modulation/semi-transparency notes of "GPU (MISC)":
* texels: 4-bit (four to a halfword, the first in the low nibble) and 8-bit (two, the first in the low byte) through a CLUT row
  (16 or 256 halfwords at the attribute's x * 16, y), 15-bit direct; texture page type 3 acts as 15-bit; coordinates are 8 bits
  and wrap; the texture window (E2h: `u' = (u & ~(mask * 8)) | ((offset & mask) * 8)`, per axis) is applied before the page;
  reads wrap at the VRAM edges;
* texel 0000h is not drawn; any other texel is drawn, its bit 15 selecting semi-transparency for a semi-transparent command
  (the page's ABR from E1h, for polygons the one their attribute just set) and becoming the pixel's bit 15 (E6h still applies:
  bit 0 forces it, bit 1 write-protects);
* modulation: `texel * colour / 80h` per channel, saturating; raw (command bit 0) ignores the colour; a flat polygon's colour
  is the first word's, a Gouraud one's is interpolated;
* the page: a polygon's second UV word is its tpage attribute: bits 0-8 and 11 replace those of E1h (GPUSTAT follows), bits
  9-10 (dither, draw-to-display) and 12-13 (the rectangle flips) are left alone; the first UV word's upper half is the CLUT.
  The attribute is taken also by a polygon too large to be drawn. A rectangle uses E1h's page and takes its CLUT from its UV
  word; E1h bits 12/13 flip it (this GPU is a v2: psx-spx says rectangle flip works on a late console, GP1(10h) 7 reads 2),
  counting `u` down / `v` down from the UV word's corner.

Further **choices** (each a `CHOICE` comment):
11. The texel coordinates of a pixel are interpolated like the colours, at the integer position (**superseded by R9**, task pcfid:
    they were barycentric round-half-up; now the 16.16 stepping), so a 1:1 mapping of an axis-aligned quad is exact and a 2:1
    minification samples `(d + 1) >> 1` where the ties fall that way (a binary-exact gradient).
12. A 5-bit texel channel `c` enters the modulation as `c << 3` (8-bit), the product is `>> 7` (floor), saturated at 255, then
    dithered (if it is) and shifted `>> 3`: a colour of 80h without dither returns `c` exactly.
13. Dithering: modulated polygons, flat or Gouraud, dither when E1h says so (kept as psx-spx says: Redux does not dither a flat
    one, R11); raw ones never (also with the Gouraud bit set, whose colours a raw texture ignores). Rectangles never dither.
14. E1h bit 11 (the 512-line page half) is ignored: the VRAM is 1 MB and GP1(09h) is not modelled.
15. A clipped rectangle keeps the texel coordinates of its own corner: pixel `(x, y)` reads `(U ± (x - x0), V ± (y - y0))` with
    x0, y0 the unclipped corner.
16. **Texture cache: not modelled.** psx-spx describes a 2 KB texture cache and a CLUT cache (flushed by GP0(01h) and by page
    changes); this renderer reads VRAM afresh for every pixel, so a texture or CLUT overwritten without a cache flush
    shows its new content at once where the hardware may still use stale entries. Round 3a: `tex-cache` matches Redux (which
    has no such cache either, so this says nothing about the hardware).

**Test** (`build/pc/pc_gpusoft`, `src/pc/gpusoft/gpusoft.c`; `tests/test_pc_gpusoft.py` builds and runs it, also under
ASan/UBSan): expected values worked out by hand from psx-spx, then compared pixel by pixel: GP1 and GPUSTAT, the length of
every command byte 00h..FFh (each with its exact words and a sentinel after it) and the class counters, polylines and their
terminator, the overrun paths, fill rounding and wrap, triangles (the top-left rule, all six vertex orders, a shared edge
covered once), quads, a Gouraud ramp with and without dither, the four semi-transparency modes, the mask bit, draw area,
offset and size limits, lines and polylines, every rectangle size, the three transfers (wrap, split data phase, overlap),
and one end-to-end scene: `ClearOTagR` + `addPrim` of hand-made packets (a `P_TAG` and raw words) drawn by `DrawOTag`
through the installed sink. It prints the scene's VRAM hash (`pc-gpusoft: scene VRAM hash 0x...`, `5f44497b`: unchanged by
round 2 and by task pcfid), the seed for round 3. Round 2 adds, in the same program: 4-bit/8-bit/15-bit texels with CLUT rows and the transparent
texel, bit-15 semi-transparency in all four modes, raw against modulated (saturation, 80h identity, black), the texture
window, every rectangle size, a clipped corner, the flip bits, textured triangles and quads (1:1 and minified), Gouraud
modulation, the dither matrix on modulated polygons, the per-polygon texpage state in GPUSTAT/E1h, the libgpu calls below
(packets word for word, `DRAWENV`/`DISPENV` end to end), and the **exit-test-1 scene**.

**The exit-test-1 scene** (`test_tim_scene`): a synthetic 4-bit TIM built in the test (psx-spx's layout: ID 10h, flags, a CLUT
block `{size, x, y, w, h, data}` and an image block the same way), uploaded with two `LoadImage` calls from the file's bytes, a
`POLY_FT4` made with `setPolyFT4`/`setXY4`/`setUV4`/`getTPage`/`getClut`, a `TILE` and a `DR_MODE` linked with `addPrim` into a
`ClearOTagR` table, `PutDrawEnv` with a background fill first, `DrawOTag`; every pixel of the 80 × 64 area is checked
against hand-derived expectations and the scene is run twice, with the table and primitives in `ps1ram` (and the TIM in
`ps1ram`) and in `PRIM_BUF` buffers (and the TIM on the stack): the VRAM hashes must be equal. It prints
`pc-gpusoft: exit-test-1 scene VRAM hash 0x4dd49c95` (also unchanged by task pcfid), the second seed for round 3.
The checks of task pcfid (`test_measured_rules`) are worked out by hand from the R rules and say which R item each pins.

