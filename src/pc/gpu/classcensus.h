#ifndef PC_GPU_CLASSCENSUS_H
#define PC_GPU_CLASSCENSUS_H

#include "common.h"

#include <stdio.h>

/* The class census (2.0 renderer, docs/design-2.0/renderer-plan.md, "Scenes for the side-by-side check"; tools/pc/vk_classcensus.py):
 * a developer hook on the software GPU's tap (gpu_soft_set_tap) that counts, per kind of drawing, the GP0 commands a run of the
 * game sends and the pass of the frame loop each kind first came in. It answers one question: which scene of the game holds a
 * dithered polygon, a texture window, a line, a VRAM copy, a read, each semi-transparency mode, the mask bit. Off by default:
 * nothing is installed until classcensus_begin; `pc_game` starts it only when the environment names a folder
 * (PC_CLASSCENSUS_DIR).
 *
 * The kinds (a closed list, classcensus_name; the rules are psx-spx's, "GPU Render Polygon/Line/Rectangle Commands", "Draw Mode
 * setting", "Texture Window setting", "Mask Bit Setting", written here from that text and from no other file of this tree):
 *   polygon, rectangle, fill, upload    the command groups 20h-3Fh, 60h-7Fh, 02h, A0h-BFh (the totals the others are parts of)
 *   line, polyline                      40h-5Fh without and with bit 27
 *   copy, read                          80h-9Fh, C0h-DFh
 *   dither-polygon                      a polygon that is Gouraud-shaded or texture-blended (textured, bit 24 clear) while the
 *                                       draw mode's bit 9 is set
 *   dither-line                         a line or polyline while the draw mode's bit 9 is set
 *   window-polygon, window-rectangle    a textured polygon or rectangle while the texture window's 20 bits are not all 0
 *   semi-0 .. semi-3                    a polygon, line or rectangle with bit 25 set, by the mode in force for it: a textured
 *                                       polygon's own texture-page word (bits 5-6), else the draw mode's bits 5-6
 *   mask-set, mask-check                a polygon, line, rectangle, upload or copy while GP0(E6h) bit 0 / bit 1 is set
 *   button-cell                         a textured rectangle whose texels meet the eight button pictures of the text font: the
 *                                       draw mode's page is the font's (VRAM 960,256) and its texel box meets columns 0-95 of
 *                                       rows 48-59 (docs/design-2.0/glyphs.md, "Which codes are button pictures": row 4 of the
 *                                       12x12 cells, codes 54h-5Bh; the game draws each glyph as one sprite). It finds the
 *                                       passes a text shows a button picture in; the texture window is not applied
 *   line-inside                         a line or polyline with a segment that can draw: its two vertices are not further
 *                                       apart than 1023 across or 511 down ("Size Restriction") and the box of the two, each
 *                                       with the drawing offset added and the sum wrapped to 11 signed bits (as the software
 *                                       GPU wraps it), meets the drawing area. The game sends lines that lie outside the area
 *                                       (the Cardon scene's 1040), which no renderer draws and no comparison can judge
 * A command is counted under every kind it belongs to. The environment is the one the command meets (the tap is called before
 * the command runs).
 *
 * What the census cannot hear it says: `heard` is the number of GP0 commands the tap got, `gpu` the number the software GPU
 * counted in the same time (gpu_soft_stats, its own decoder), and with them the GPU's own polygon, line, rectangle, fill and
 * transfer counts. Another owner of the tap (a GPU capture, the flicker recorder) or a run without a renderer makes them differ
 * or leaves both 0; the tool refuses such a table. */

enum {
    CC_POLYGON, CC_RECTANGLE, CC_FILL, CC_UPLOAD, CC_LINE, CC_POLYLINE, CC_COPY, CC_READ, CC_DITHER_POLYGON, CC_DITHER_LINE,
    CC_WINDOW_POLYGON, CC_WINDOW_RECTANGLE, CC_SEMI_0, CC_SEMI_1, CC_SEMI_2, CC_SEMI_3, CC_MASK_SET, CC_MASK_CHECK, CC_BUTTON_CELL,
    CC_LINE_INSIDE, CC_COUNT
};

/* the kind's name in the table, NULL past the list */
const char *classcensus_name(int kind);

/* The kinds of one GP0 command (its first word `word0`; `tpage_word` the word that holds a textured polygon's texture page, read
 * only for one) under the drawing environment `env` (the six GP0(E1h..E6h) words): a bit per kind, 1u << CC_*. */
u32 classcensus_kinds(u32 word0, u32 tpage_word, const u32 *env);

/* Whether the GP0 command `words` (`count` words) is of the kind button-cell under the environment `env`: the one kind that reads
 * more of a command than classcensus_kinds gets. */
int classcensus_button_cell(const u32 *words, u32 count, const u32 *env);

/* Whether the GP0 command `words` (`count` words) is of the kind line-inside under the environment `env`. */
int classcensus_line_inside(const u32 *words, u32 count, const u32 *env);

/* Starts the census: clears its counts and takes the tap. `pass` gives the frame loop's pass (NULL: 0). -1 with a message when
 * one is already live. */
int classcensus_begin(u32 (*pass)(void), char *err, size_t err_size);

int classcensus_active(void);

/* Removes the tap, whoever holds it then; the counts stay readable until the next classcensus_begin. */
void classcensus_end(void);

/* Writes the table (the format tools/pc/vk_classcensus.py reads: a `# classcensus 1` head line, one kind a line, every kind of
 * the list, a `# end rows=N` line last). 0, or -1 when a write failed. */
int classcensus_write(FILE *f, const char *leg);

/* What pc_game does with PC_CLASSCENSUS_DIR (NULL or empty `dir`: nothing, 0): classcensus_begin, and at exit the table goes to
 * DIR/<name>.classcensus.txt, <name> being fbcensus_leg_name's of `leg` (the last --press-file; `run` without one). DIR must
 * exist and is opened here. The table is written under <name>.classcensus.txt.tmp, created there exclusively, and takes its
 * final name only if that name is free (never over a file: a second run with the same name leaves the first table as it is,
 * says so on stderr and writes none). A table that cannot be written is one line on stderr at exit; the exit status does not
 * change (the tool reports the missing table as a GAP). -1 with a message on failure. The Windows build has no writer: one line
 * on stderr, no census, 0. */
int classcensus_begin_dir(const char *dir, const char *leg, u32 (*pass)(void), char *err, size_t err_size);

#endif /* PC_GPU_CLASSCENSUS_H */
