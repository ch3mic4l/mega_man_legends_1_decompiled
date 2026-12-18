/* LOGO.EXE: the rest of the logo program after Logo_movie_read_start (CD read callback and control helpers, the logo scenes),
 * a separate file only because Logo_movie_read_start before it has its own compiler setting (docs/compiler.md, 2026-11-02). */
#include "common.h"
#include "memmap.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/libsnd.h"

typedef struct {
    s32 code;
    s32 src;
    s32 last_frame;
    u16 skip_mask;
} LogoCmd;

extern u8 Logo_strip_ready[4];
extern LogoCmd *Logo_cmd_tail;
extern u8 Logo_cmd_queue[];
extern volatile u8 Logo_cd_status;
extern u8 Logo_cd_idle;
extern u8 Logo_cd_errors;
extern u8 Logo_cd_mode;
extern u8 Logo_cd_result[8];
extern s32 Logo_cd_wait_frames;
extern s32 Logo_strip_wait_for_first_sector;
extern u32 Logo_strip_write_addr;
extern s32 Logo_strip_write_idx;

void Logo_cd_control(u8 cmd, u8 *param, u8 *result);
void Logo_cd_control_b(u8 cmd, u8 *param, u8 *result);
void Logo_display_setup(s32 idx);
void Logo_movie_read_start(s32 file);
void Logo_fade_setup(void);
void Logo_scene_run(void);

typedef struct {
    u8 pad0[0xA];
    u16 screen_y;
    u8 padC[0x1E];
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 bg_r;
    u8 bg_g;
    u8 bg_b;
    u8 pad30[0x40];
    u32 ot[8];
} LogoBuf;

extern LogoBuf *Logo_cur_buf;
extern LogoBuf Logo_bufs[2];

/* The CdReady callback of the movie read: copies each sector (0x800 bytes) of a movie strip into the strip buffer being filled (LOGO_STRIP_BUF,
 * four buffers of 0x8000 bytes, Logo_strip_write_idx the one being filled, Logo_strip_write_addr its address): the 0x20-byte header goes to a table at the start of the
 * buffer indexed by the sector's number, the 0x7E0 data bytes behind it. When the last sector of the strip is in, the buffer's ready flag
 * Logo_strip_ready is set and the next buffer is started. A buffer still marked ready makes it wait (Logo_strip_wait_for_first_sector set); a result other than
 * 1 (data ready) sets the status 0x80, error flag 4 and removes the callback. */
void Logo_cd_ready_cb(u8 result_code, u8 *result) {
    u32 *sector;
    u32 *out;
    u16 *sector_hdr;
    s32 word;

    Logo_cd_wait_frames = 0x80;
    if (result_code == 1) {
        CdGetSector(MEMMAP_PTR(LOGO_SECTOR_BUF), 0x200);
        sector_hdr = (u16 *)MEMMAP_PTR(LOGO_SECTOR_BUF);
        if (Logo_strip_wait_for_first_sector != 0) {
            if (sector_hdr[2] != 0) {
                return;
            }
            Logo_strip_wait_for_first_sector = 0;
        }
        if (Logo_strip_ready[Logo_strip_write_idx] != 0) {
            Logo_strip_wait_for_first_sector = result_code;
            return;
        }
        sector = (u32 *)MEMMAP_PTR(LOGO_SECTOR_BUF);
        out = (u32 *)MEMMAP_PTR(Logo_strip_write_addr + (sector_hdr[2] << 5));
        for (word = 0; word < 8; word++) {
            *out++ = *sector++;
        }
        sector = (u32 *)MEMMAP_PTR(LOGO_SECTOR_BUF + 0x20);
        out = (u32 *)MEMMAP_PTR(Logo_strip_write_addr + (sector_hdr[3] << 5) + sector_hdr[2] * 0x7E0);
        for (word = 0; word < 0x1F8; word++) {
            *out++ = *sector++;
        }
        if ((sector_hdr[3] & 0xFFFF) == sector_hdr[2] + 1) {
            Logo_strip_ready[Logo_strip_write_idx] = 1;
            Logo_strip_write_idx = (Logo_strip_write_idx + 1) & 3;
            Logo_strip_write_addr = LOGO_STRIP_BUF + (Logo_strip_write_idx << 15);
        }
    } else {
        Logo_cd_status = 0x80;
        Logo_cd_errors |= 4;
        CdReadyCallback(NULL);
    }
}

/* Waits until CdSync reports the last command done, then repeats CdControl until the drive accepts command `cmd`. */
void Logo_cd_control(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

/* The same with CdControlB. */
void Logo_cd_control_b(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

/* Sets the CD mode byte Logo_cd_mode to `mode` and sends CdlSetmode (0xE) when it differs from the current one; wait counter Logo_cd_wait_frames is 2 when
 * bit 0x80 of the mode changed, else 0. */
void Logo_cd_set_mode(u8 mode) {
    Logo_cd_wait_frames = 0;
    if (Logo_cd_mode != mode) {
        if ((Logo_cd_mode & 0x80) != (mode & 0x80)) {
            Logo_cd_wait_frames = 2;
        }
        Logo_cd_mode = mode;
        Logo_cd_control_b(0xE, &Logo_cd_mode, Logo_cd_result);
    }
}

/* Appends a movie command (code 5) to the queue Logo_cmd_queue: `src` is the movie's source for Logo_movie_read_start, `last_frame` the number of its last
 * frame, `skip_mask` the pad buttons that cut it short. */
void Logo_cmd_enqueue_movie(s32 src, s32 last_frame, s16 skip_mask) {
    Logo_cmd_tail->code = 5;
    Logo_cmd_tail->src = src;
    Logo_cmd_tail->last_frame = last_frame;
    Logo_cmd_tail->skip_mask = skip_mask;
    Logo_cmd_tail += 1;
}

/* Nonzero while the command queue holds a command. */
s32 Logo_cmd_pending(void) {
    return Logo_cmd_tail != (LogoCmd *)Logo_cmd_queue;
}

typedef struct {
    P_TAG tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    u8 u0;
    u8 v0;
    u16 clut;
    s16 w;
    s16 h;
} LogoPoly;

extern u8 Logo_scene;
extern u8 Logo_scene_step;
extern u8 Logo_fade_level;
extern u8 Logo_fade_hold;
extern LogoPoly Logo_fade_sprites[];
extern u8 Logo_fade_draw_modes[];

extern u8 Logo_fade_image_data[];

/* Called once by Logo_main after the system set-up, before its frame loop (FUNCTIONAL). */
#ifdef NON_MATCHING
/* Sets up the logo fade: scene 2 at step 0 with level and hold 0, loads two images from Logo_fade_image_data into VRAM, then builds
 * both buffers' 80 sprites (5 rows of 4x4 cells of 32x64) and 5 draw-mode packets each (Logo_fade_draw_modes, tpages 10..14).
 * Not matching: the original sets the four state bytes with two word stores (2 and 0 over Logo_scene..+3 and
 * Logo_fade_level..+3, whose other bytes nothing reads); these are four byte stores (docs/hard.md, func_80011DA8): 7 differing
 * lines, 496 vs 480 B (m7-ubfree1; the same body with the two word stores is a MATCH). The counters are unsigned (sltiu), each
 * chained store sets the back sprite first, and row is reused as the mode loop's counter (the asm keeps both in s2). */
void Logo_fade_setup(void) {
    RECT rect;
    u8 *tim = Logo_fade_image_data;
    LogoPoly *front;
    LogoPoly *back;
    u32 row;
    u32 col;
    u32 cell;

    Logo_scene = 2;
    Logo_scene_step = 0;
    Logo_fade_level = 0;
    Logo_fade_hold = 0;
    rect.x = 0;
    rect.y = 0xF0;
    rect.w = 0x100;
    rect.h = 1;
    LoadImage(&rect, tim + 0x14);
    rect.x = 0x280;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0x100;
    LoadImage(&rect, tim + 0x220);
    front = Logo_fade_sprites;
    back = Logo_fade_sprites + 80;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 4; col++) {
            for (cell = 0; cell < 4; cell++) {
                setlen(front, 4);
                setcode(front, 0x64);
                setlen(back, 4);
                setcode(back, 0x64);
                front->x0 = back->x0 = row * 128 + col * 32;
                front->y0 = back->y0 = cell * 64;
                front->u0 = back->u0 = col * 32;
                front->v0 = back->v0 = cell * 64;
                front->clut = back->clut = 0x3C00;
                front->r0 = back->r0 = 0;
                front->g0 = back->g0 = 0;
                front->b0 = back->b0 = 0;
                front->w = back->w = 32;
                front->h = back->h = 64;
                front++;
                back++;
            }
        }
    }
    {
        u8 *pkt = Logo_fade_draw_modes;
        u8 *pkt2 = Logo_fade_draw_modes + 0x3C;

        for (row = 0; row < 5; row++) {
            SetDrawMode(pkt, 0, 0, (row + 10) | 0x80, NULL);
            SetDrawMode(pkt2, 0, 0, (row + 10) | 0x80, NULL);
            pkt += 0xC;
            pkt2 += 0xC;
        }
    }
}
#else
/* PS1EXACT(M27 wide-store): reset two words across separately declared state bytes. */
void Logo_fade_setup(void) {
    RECT rect;
    u8 *tim = Logo_fade_image_data;
    LogoPoly *front;
    LogoPoly *back;
    u32 row;
    u32 col;
    u32 cell;

    *(u32 *)&Logo_scene = 2;
    *(u32 *)&Logo_fade_level = 0;
    rect.x = 0;
    rect.y = 0xF0;
    rect.w = 0x100;
    rect.h = 1;
    LoadImage(&rect, tim + 0x14); /* PS1-layout: TIM palette data */
    rect.x = 0x280;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0x100;
    LoadImage(&rect, tim + 0x220); /* PS1-layout: TIM pixel data */
    front = Logo_fade_sprites;
    back = Logo_fade_sprites + 80;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 4; col++) {
            for (cell = 0; cell < 4; cell++) {
                setlen(front, 4);
                setcode(front, 0x64);
                setlen(back, 4);
                setcode(back, 0x64);
                front->x0 = back->x0 = row * 128 + col * 32;
                front->y0 = back->y0 = cell * 64;
                front->u0 = back->u0 = col * 32;
                front->v0 = back->v0 = cell * 64;
                front->clut = back->clut = 0x3C00;
                front->r0 = back->r0 = 0;
                front->g0 = back->g0 = 0;
                front->b0 = back->b0 = 0;
                front->w = back->w = 32;
                front->h = back->h = 64;
                front++;
                back++;
            }
        }
    }
    {
        u8 *pkt = Logo_fade_draw_modes;
        u8 *pkt2 = Logo_fade_draw_modes + 0x3C;

        for (row = 0; row < 5; row++) {
            SetDrawMode(pkt, 0, 0, (row + 10) | 0x80, NULL);
            SetDrawMode(pkt2, 0, 0, (row + 10) | 0x80, NULL);
            pkt += 0xC;
            pkt2 += 0xC;
        }
    }
}
#endif

/* Draws the logo with every polygon at grey level `val`: for the current buffer's set of 5 rows, adds 16 polygons (Logo_fade_sprites, 80 per
 * buffer) after setting their colour, then the row's draw-mode packet (Logo_fade_draw_modes, 12 bytes each), to the first ordering table entry. */
void Logo_fade_draw(u8 val) {
    LogoPoly *prim;
    u8 *mode_pkt;
    s32 row;
    s32 col;

    prim = Logo_fade_sprites + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 80;
    mode_pkt = Logo_fade_draw_modes + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 0x3C;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 16; col++) {
            prim->b0 = val;
            prim->g0 = val;
            prim->r0 = val;
            addPrim((u32 *)Logo_cur_buf->ot[0], prim);
            prim++;
        }
        addPrim((u32 *)Logo_cur_buf->ot[0], mode_pkt);
        mode_pkt += 0xC;
    }
}

/* Scene 0, the logo fade: Logo_scene_step is its step. Step 0 raises the grey level Logo_fade_level by 4 a frame to 0x80, step 1 holds it 100 frames
 * (Logo_fade_hold), step 2 lowers it by 4 a frame to below 0; each frame draws the logo at that level (Logo_fade_draw). After the fade the scene
 * number Logo_scene moves on. */
void Logo_scene_fade(void) {
    switch (Logo_scene_step) {
    case 0:
        Logo_fade_level += 4;
        if (Logo_fade_level >= 0x80) {
            Logo_scene_step += 1;
            Logo_fade_level = 0x80;
        }
        Logo_fade_draw(Logo_fade_level);
        break;
    case 1:
        Logo_fade_hold += 1;
        if (Logo_fade_hold == 0x64) {
            Logo_fade_level = 0x80;
            Logo_fade_hold = 0;
            Logo_scene_step++;
        }
        Logo_fade_draw(0x80);
        break;
    case 2:
        Logo_fade_level -= 4;
        if (Logo_fade_level >= 0x80) {
            Logo_scene_step = 0;
            Logo_fade_level = 0;
            Logo_scene += 1;
        }
        Logo_fade_draw(Logo_fade_level);
        break;
    }
}

/* Scene 1: sets the display up for width index 0 (320 wide) and waits until the command queue is empty, then moves to the next scene. */
void Logo_scene_wait(void) {
    s32 pad[2]; /* unused 8-byte local area, sibling of Logo_scene_movie: both allocate a 32 B frame and save only ra at sp+24 */

    switch (Logo_scene_step) {
    case 0:
        Logo_display_setup(0);
        Logo_scene_step += 1;
        break;
    case 1:
        if (Logo_cmd_pending() == 0) {
            Logo_scene_step = 0;
            Logo_scene += 1;
        }
        break;
    }
}

/* Scene 2: sets the display up for width index 0 and queues the movie (Logo_cmd_enqueue_movie with source 0xD0, last frame 0x91, skip buttons 0x2008),
 * then waits until the queue is empty and moves to the next scene. */
void Logo_scene_movie(void) {
    s32 pad[2]; /* unused 8-byte local area, sibling of Logo_scene_wait: both allocate a 32 B frame and save only ra at sp+24 */

    switch (Logo_scene_step) {
    case 0:
        Logo_display_setup(0);
        Logo_cmd_enqueue_movie(0xD0, 0x91, 0x2008);
        Logo_scene_step += 1;
        break;
    case 1:
        if (Logo_cmd_pending() == 0) {
            Logo_scene_step = 0;
            Logo_scene += 1;
        }
        break;
    }
}

typedef struct {
    P_TAG tag;
    u32 code[2];
} LogoDrMode;

extern u8 Logo_launch_image_data[];
extern char Logo_exec_path[];
extern LogoPoly Logo_launch_sprites[2];
extern LogoDrMode Logo_launch_draw_modes[2];
extern LogoDrMode Logo_launch_draw_mode1;

/* Scene 3, the last: step 0 sets the display up and loads the two small images (the CLUT at (0, 0xF1) and the 0x24 x 0x20 patch at (0x280, 0x100))
 * and builds the two sprite packets and draw-mode packets (Logo_launch_sprites, Logo_launch_draw_modes, Logo_launch_draw_mode1); step 1 waits a frame; step 2 shuts the pad
 * and sound down and starts the main executable with LoadExec (path string Logo_exec_path, stack 0x801FFF00). Every frame it adds the sprite and the
 * draw mode of the current buffer to the ordering table. */
void Logo_scene_launch(void) {
    RECT rect;
    u8 *image;
    s32 buf_idx;

    switch (Logo_scene_step) {
    case 0:
        Logo_display_setup(0);
        image = Logo_launch_image_data;
        rect.x = 0;
        rect.y = 0xF1;
        rect.w = 0x10;
        rect.h = 1;
        LoadImage(&rect, image + 0x14);
        rect.x = 0x280;
        rect.y = 0x100;
        rect.w = 0x24;
        rect.h = 0x20;
        LoadImage(&rect, image + 0x40);
        Logo_launch_sprites[0].tag.len = 4;
        Logo_launch_sprites[0].code = 0x64;
        Logo_launch_sprites[1].tag.len = 4;
        Logo_launch_sprites[1].code = 0x64;
        Logo_launch_sprites[1].r0 = 0x80;
        Logo_launch_sprites[0].r0 = 0x80;
        Logo_launch_sprites[1].g0 = 0x80;
        Logo_launch_sprites[0].g0 = 0x80;
        Logo_launch_sprites[1].b0 = 0x80;
        Logo_launch_sprites[0].b0 = 0x80;
        Logo_launch_sprites[1].x0 = 0xA0;
        Logo_launch_sprites[0].x0 = 0xA0;
        Logo_launch_sprites[1].y0 = 0xC8;
        Logo_launch_sprites[0].y0 = 0xC8;
        Logo_launch_sprites[1].w = 0x90;
        Logo_launch_sprites[0].w = 0x90;
        Logo_launch_sprites[1].h = 0x20;
        Logo_launch_sprites[0].h = 0x20;
        Logo_launch_sprites[1].clut = 0x3C40;
        Logo_launch_sprites[0].clut = 0x3C40;
        Logo_launch_sprites[1].u0 = 0;
        Logo_launch_sprites[0].u0 = 0;
        Logo_launch_sprites[1].v0 = 0;
        Logo_launch_sprites[0].v0 = 0;
        SetDrawMode(&Logo_launch_draw_modes[0], 0, 0, 0x1A, NULL);
        SetDrawMode(&Logo_launch_draw_mode1, 0, 0, 0x1A, NULL);
        Logo_scene_step += 1;
        break;
    case 1:
        Logo_scene_step += 1;
        break;
    case 2:
        DrawSync(0);
        SendPAD();
        StopPAD();
        _96_init();
        LoadExec(Logo_exec_path, 0x801FFF00, 0);
        break;
    }
    buf_idx = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    addPrim(Logo_cur_buf->ot, &Logo_launch_sprites[buf_idx]);
    addPrim(Logo_cur_buf->ot, &Logo_launch_draw_modes[buf_idx]);
}

typedef void (*LogoFn)(void);
extern LogoFn Logo_scene_table[];
/* Runs the current scene: calls Logo_scene_table[Logo_scene] (the logo fade, two waiting scenes and the one that starts the main program). */
void Logo_scene_run(void) {
    Logo_scene_table[Logo_scene]();
}
