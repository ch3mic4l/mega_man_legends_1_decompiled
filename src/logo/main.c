#include "common.h"
#include "memmap.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/libsnd.h"

/* One record of the command queue Logo_cmd_queue (16 bytes each, a zero code ends the list). The only code in use is 5, the movie player (table Logo_cmd_handlers),
 * filled in by Logo_cmd_enqueue_movie: `src` is the movie's file table index, passed to Logo_movie_read_start (it starts the CD read of the movie), `last_frame` is the frame number
 * after which the movie is over, `skip_mask` the pad buttons that cut it short. */
typedef struct {
    s32 code;
    s32 src;
    s32 last_frame;
    u16 skip_mask;
} LogoCmd;

extern volatile s32 Logo_vsync_count;
extern u8 Logo_strip_ready[4];
extern s32 Logo_strip_read_idx;
extern LogoCmd *Logo_cmd_tail;
extern u8 Logo_cmd_queue[];

extern volatile u8 Logo_cd_status;
extern u8 Logo_cd_idle;
extern u8 Logo_cd_errors;

extern u8 Logo_cd_mode;
extern u8 Logo_cd_result[8];
extern s32 Logo_cd_wait_frames;
extern s32 Logo_movie_on;
extern s32 *Logo_cmd_head;

void Logo_cd_sync_cb(u8 intr, u8 *result);
void Logo_cd_control(u8 cmd, u8 *param, u8 *result);
void Logo_cd_control_b(u8 cmd, u8 *param, u8 *result);

extern s32 Logo_movie_state;
extern s32 D_80059C24;

/* One of the two display buffers: a DISPENV at +0 and a DRAWENV at +0x14 (psyq/libgpu.h) followed by its 8-entry ordering table. The fields named
 * here are the ones Logo_buf_reset stores (DISPENV screen.y, DRAWENV dtd, dfe, isbg, r0, g0, b0). */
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

void Logo_buf_reset(LogoBuf *buf);

extern LogoBuf *Logo_cur_buf;
extern LogoBuf Logo_bufs[2];

/* A pad's 8-byte receive buffer (InitPAD) at +0, then what Logo_pad_update derives from it every frame; the same layout as the main
 * program's PadState (game.c, where `edge.e.prev` / `edge.e.pressed` are `edge.half[0]` / `edge.half[1]` here), cut to what this program uses. Buttons are the PS1 bits (0x8 Start, 0x10 Up, 0x20 Right, 0x40 Down, 0x80 Left,
 * 0x200 R2). */
typedef struct {
    u8 id;            /* receive buffer byte 0: 0xFF when no pad answered */
    u8 info;          /* byte 1: the controller type in its high nibble */
    u16 raw;          /* bytes 2-3: the button bits, 0 = pressed */
    u32 data;         /* bytes 4-7: the analog bytes */
    u8 pad8[0x1C];
    u8 type;          /* info >> 4, or 0xFF when no pad answered */
    u8 flags;         /* bit 1 takes the value bit 0 had last frame */
    u16 now;          /* the buttons down now (bit set = pressed) */
    union {
        u16 half[2];     /* [0] `now` of the previous frame, [1] the buttons that went down this frame */
        u32 clear;       /* the no-pad path clears both with one word store */
    } edge;
    u16 released;     /* the buttons that went up this frame */
    u8 pad2E[2];
    u32 data2;        /* `data` as of the call */
    union {
        s32 word;     /* 0x4001 after InitPAD */
        u8 byte[4];
    } config;         /* byte 2 (PadState's flag36) follows flags bits 0-1: set when they read 1, cleared when 2 */
} LogoPad;

/* the pad buffers are also copied as plain bytes (align 1, so the copy is an unaligned block move) */
typedef struct {
    u8 b[0x38];
} LogoPadRaw;

typedef union {
    LogoPad pad;
    LogoPadRaw raw;
} LogoPadBuf;

extern LogoPadBuf Logo_pad0;
extern LogoPadBuf Logo_pad1;
extern RECT Logo_init_clear_rect;
extern s32 D_80059BBC;

void Logo_cd_init(void);
void Logo_display_setup(s32 idx);
s32 Logo_vsync_cb(void);
void __main(void);
void Logo_system_init(void);
void Logo_pads_update(void);
void Logo_movie_upload(void);
void Logo_cd_step(void);
void Logo_fade_setup(void);
void Logo_scene_run(void);

/* The LOGO executable's entry (after __main): sets the system up (Logo_system_init), then loops once per game frame. Each pass waits until the
 * vsync counter Logo_vsync_count reaches the frames-per-update byte (scratchpad byte 1), puts the display and draw environments of the buffer that was
 * filled last, uploads the movie slices (Logo_movie_upload), draws its ordering table, polls both pads, swaps the buffer (scratchpad byte 0 toggles
 * between Logo_bufs[0] and [1]) and clears its ordering table; then runs the current scene (Logo_scene_run) and the CD command step
 * (Logo_cd_step) and waits for the GPU. The scenes end by starting the main executable (Logo_scene_launch). */
void Logo_main(void) {
    __main();
    Logo_system_init();
    VSync(0);
    SetDispMask(1);
    Logo_fade_setup();
    while (1) {
        while ((u32)Logo_vsync_count < *(u8 *)MEMMAP_PTR(SCRATCHPAD(1))) {
        }
        Logo_vsync_count = 0;
        PutDispEnv(Logo_cur_buf);
        PutDrawEnv((u8 *)Logo_cur_buf + 0x14);
        Logo_movie_upload();
        DrawOTag(Logo_cur_buf->ot);
        Logo_pads_update();
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) ^= 1;
        Logo_cur_buf = &Logo_bufs[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
        ClearOTag(Logo_cur_buf->ot, 8);
        Logo_scene_run();
        Logo_cd_step();
        DrawSync(0);
    }
}

/* One-time set-up of the LOGO program: callbacks, the CD driver state (Logo_cd_init), the sound system, the GPU and the MDEC, NTSC video mode,
 * both pads (receive buffers Logo_pad0 and Logo_pad1, config word 0x4001), a cleared frame buffer, the two display buffers (Logo_display_setup with
 * width index 1), the buffer parity and frames-per-update (2) in the scratchpad, the vsync callback Logo_vsync_cb and serial (CD audio) volume
 * 0x7F on both channels. */
void Logo_system_init(void) {
    ResetCallback();
    Logo_cd_init();
    SsInit();
    VSync(0);
    ResetGraph(0);
    DecDCTReset(0);
    SetVideoMode(0);
    InitPAD(&Logo_pad0.pad, 8, &Logo_pad1.pad, 8);
    Logo_pad0.pad.config.word = 0x4001;
    Logo_pad1.pad.config.word = 0x4001;
    StartPAD();
    ChangeClearPAD(0);
    ClearImage(&Logo_init_clear_rect, 0, 0, 0);
    Logo_display_setup(1);
    Logo_cur_buf = Logo_bufs;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    VSyncCallback(Logo_vsync_cb);
    D_80059BBC = 0;
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
}

extern s16 Logo_width_table[];

/* Sets up both display buffers for the width Logo_width_table[width_idx] (0x140 or 0x280) by 0xF0: buffer 0 draws at y 0 and shows y 0x100, buffer 1
 * the other way round (double buffering), then resets both (Logo_buf_reset). */
void Logo_display_setup(s32 width_idx) {
    LogoBuf *disp0;
    LogoBuf *disp1;

    SetDefDrawEnv((u8 *)&Logo_bufs[0] + 0x14, 0, 0, Logo_width_table[width_idx], 0xF0);
    disp0 = &Logo_bufs[0];
    SetDefDispEnv(disp0, 0, 0x100, Logo_width_table[width_idx], 0xF0);
    SetDefDrawEnv((u8 *)&Logo_bufs[1] + 0x14, 0, 0x100, Logo_width_table[width_idx], 0xF0);
    disp1 = &Logo_bufs[1];
    SetDefDispEnv(disp1, 0, 0, Logo_width_table[width_idx], 0xF0);
    Logo_buf_reset(disp0);
    Logo_buf_reset(disp1);
}

/* Empties the buffer's ordering table and sets the draw environment to clear the screen to black (isbg 1, colour 0, dither and drawing-to-display
 * flags off) and the display's screen y to 0. */
void Logo_buf_reset(LogoBuf *buf) {
    ClearOTag(buf->ot, 8);
    buf->screen_y = 0;
    buf->dtd = 0;
    buf->dfe = 0;
    buf->isbg = 1;
    buf->bg_r = 0;
    buf->bg_g = 0;
    buf->bg_b = 0;
}

/* Updates one pad's state from its receive buffer: the controller type, the buttons down now (`now`, inverted from the raw bits), the buttons
 * that went down (`edge.half[1]`) and up (`released`) since last frame, and the analog bytes (`data2`). A buffer whose status is 0xFF (no pad answered)
 * clears them all. Bit 1 of `flags` takes over bit 0, and the config byte 2 follows those two bits (1 sets it, 2 clears it). */
void Logo_pad_update(LogoPad *pad) {
    if (pad->id == 0xFF) {
        pad->type = 0xFF;
        pad->flags = 0;
        pad->now = 0;
        pad->data2 = 0;
        pad->edge.clear = 0;
        return;
    }
    pad->type = pad->info >> 4;
    pad->edge.half[0] = pad->now;
    pad->data2 = pad->data;
    pad->now = ~pad->raw;
    pad->edge.half[1] = pad->now & ~pad->edge.half[0];
    pad->released = pad->edge.half[0] & ~pad->now;
    if ((pad->flags & 3) == 1) {
        pad->config.byte[2] = 1;
    }
    if ((pad->flags & 3) == 2) {
        pad->config.byte[2] = 0;
    }
    {
        u32 previous_flag_bit = (pad->flags & 1) << 1;

        pad->flags = (pad->flags & 0xFD) | previous_flag_bit;
    }
}

/* Updates both pads. */
void Logo_pads_update(void) {
    Logo_pad_update(&Logo_pad0.pad);
    Logo_pad_update(&Logo_pad1.pad);
}

/* The vsync callback: counts vsyncs in Logo_vsync_count (the main loop zeroes it each game frame) and returns the count. */
s32 Logo_vsync_cb(void) {
    Logo_vsync_count += 1;
    return Logo_vsync_count;
}

/* A debug viewer, not called from the LOGO program's scenes: scrolls the display with pad 2's direction buttons (8 pixels per frame) until Start
 * or R2 goes down, then puts both pad records back as they were. */
void Logo_debug_scroll_view(void) {
    u8 env[0x14];
    LogoPadRaw saved_pad0;
    LogoPadRaw saved_pad1;
    s32 scroll_x;
    s32 scroll_y;

    saved_pad0 = Logo_pad0.raw;
    saved_pad1 = Logo_pad1.raw;
    scroll_y = 0;
    scroll_x = 0;
    while (1) {
        Logo_pads_update();
        if (Logo_pad1.pad.now & 0x10) {
            scroll_y -= 8;
        }
        if (Logo_pad1.pad.now & 0x40) {
            scroll_y += 8;
        }
        if (Logo_pad1.pad.now & 0x20) {
            scroll_x += 8;
        }
        if (Logo_pad1.pad.now & 0x80) {
            scroll_x -= 8;
        }
        if (Logo_pad1.pad.edge.half[1] & 8) {
            break;
        }
        if (Logo_pad1.pad.edge.half[1] & 0x200) {
            break;
        }
        SetDefDispEnv(env, scroll_x, scroll_y, 0x140, 0xF0);
        VSync(0);
        PutDispEnv(env);
    }
    Logo_pad0.raw = saved_pad0;
    Logo_pad1.raw = saved_pad1;
}

extern u8 D_80059BC9;
extern u8 D_80059BCA;
extern s32 D_80059C00;
extern u8 D_80059C48;
extern u8 D_80059C74;

/* Initialises the CD side: waits for CdInit, clears the loader's flags, sends CdlSetmode (0xE, mode byte Logo_cd_mode = 0) and empties the command
 * queue Logo_cmd_queue (16 records of 16 bytes); head Logo_cmd_head and tail Logo_cmd_tail both point at its start. */
void Logo_cd_init(void) {
    s32 i;

    while (CdInit() == 0) {
    }
    D_80059BCA = 0;
    D_80059C00 = 0;
    Logo_cd_status = 0;
    D_80059C74 = 7;
    Logo_cd_mode = 0;
    D_80059C48 = 0;
    D_80059BCA = 0;
    Logo_cd_control_b(0xE, &Logo_cd_mode, Logo_cd_result);
    Logo_cd_idle = 1;
    for (i = 0xF0; i >= 0; i -= 0x10) {
        *(s32 *)(Logo_cmd_queue + i) = 0;
    }
    Logo_cmd_head = (s32 *)Logo_cmd_queue;
    Logo_cmd_tail = (LogoCmd *)Logo_cmd_queue;
    Logo_cd_wait_frames = 0;
    Logo_movie_on = 0;
    D_80059C24 = 0;
    Logo_movie_state = 0;
    D_80059BC9 = 0;
}

/* The handler of command codes 0..4 in Logo_cmd_handlers: does nothing. */
void Logo_cmd_nop(void) {
}

/* Takes the current strip buffer if the CD callback has filled it: returns 0 while Logo_strip_ready[Logo_strip_read_idx] is clear, else 1 with
 * `*header` the buffer's start (LOGO_STRIP_BUF + 0x8000 per buffer) and `*strip` that start plus 32 times the halfword at +6 of the buffer, the
 * data the movie player hands to DecDCTvlc. The buffer is given back with Logo_strip_release.
 * MATCHING (m7-swfix17; was INCLUDE_ASM at 1 differing line, docs/hard.md): the halfword is read through the literal address LOGO_STRIP_BUF + 6,
 * which assembles to the asm's `addu at,a1,at` (the shifted index first); the symbol form `(u8 *)&D_80100006 + off` put the base first. */
s32 Logo_strip_get(s32 *strip, s32 **header) {
    s32 off;

    if (Logo_strip_ready[Logo_strip_read_idx] == 0) {
        return 0;
    }
    off = Logo_strip_read_idx << 15;
    *header = (s32 *)(off + LOGO_STRIP_BUF);
    *strip = (Logo_strip_read_idx << 15) + LOGO_STRIP_BUF + (*(u16 *)((u8 *)MEMMAP_PTR(LOGO_STRIP_BUF + 6) + off) << 5);
    return 1;
}

/* Gives the current strip buffer back: clears its ready flag Logo_strip_ready[Logo_strip_read_idx] and moves on to the next of the four (Logo_strip_read_idx wraps at 4).
 * The ready callback Logo_cd_ready_cb fills them in the same order. */
void Logo_strip_release(void) {
    Logo_strip_ready[Logo_strip_read_idx] = 0;
    Logo_strip_read_idx = (Logo_strip_read_idx + 1) & 3;
}

extern u32 Logo_slice_count;
extern u8 *Logo_slice_dst;
extern volatile s32 Logo_decode_busy;
extern RECT Logo_slice_rects[];
extern s32 Logo_frame_parity;
extern s32 Logo_last_frame;
extern s32 Logo_movie_stop_flag;
void Logo_slice_done_cb(void);
void Logo_cd_stop(void);
void Logo_cd_set_volume(u8 vol);
void Logo_movie_read_start(s32 file);
void Logo_cd_set_mode(u8 mode);
void Logo_cmd_pop(void);
void Logo_strip_release(void);

/* The movie player, the handler of command code 5 (table Logo_cmd_handlers), run every frame from Logo_cd_step. Logo_movie_state is its state:
 * 0 stops any CD audio (Logo_cd_stop if the drive is not idle), clears the screen and fills the slice rectangle tables Logo_slice_rects (two sets of 20
 * 16x240 slices, the second 0x100 lines down); 1 waits for the drive and sets the CD mode 0xC8 (Logo_cd_set_mode); 2 waits out the mode-change delay Logo_cd_wait_frames, then starts the read of the
 * movie (Logo_movie_read_start), the CD volume up (Logo_cd_set_volume) and hands the first strip to the MDEC (DecDCTvlc); 3 per frame: takes the next strip
 * (Logo_strip_get), moves to state 4 when the frame number reaches `last_frame` or a button of `skip_mask` was pressed or an error flag (Logo_cd_errors) or Logo_movie_stop_flag is set,
 * and decodes it twenty slices at a time (Logo_slice_done_cb is the MDEC output callback, Logo_frame_parity the buffer parity); 4 turns the callback off and
 * stops the drive; 5 ends the command (Logo_cmd_pop) and puts the frames-per-update back to 2. A strip that never arrives within 0x3FFFFF tries sets
 * the error bit 0x10, resets the CD and stores 0xFF (`invalid_mode`) in the CD mode byte so that the next mode request is sent. */
void Logo_movie_step(void) {
    RECT clear_rect;
    s32 strip;
    s32 *header;
    s32 i;
    u32 tries;
    s32 got_strip;
    s32 invalid_mode;
    u32 max_tries;
    RECT *rect_a;
    RECT *rect_b;

    switch (Logo_movie_state) {
    case 0:
        if (Logo_cd_idle == 0) {
            Logo_cd_stop();
        }
        clear_rect.w = 0x140;
        clear_rect.x = 0;
        clear_rect.y = 0;
        clear_rect.h = 0x1E0;
        Logo_movie_state += 1;
        ClearImage(&clear_rect, 0, 0, 0);
        DrawSync(0);
        rect_a = Logo_slice_rects;
        rect_b = Logo_slice_rects + 20;
        for (i = 0; i < 20; i++) {
            rect_b->x = i * 16;
            rect_a->x = i * 16;
            rect_a->y = 0;
            rect_b->y = 0x100;
            rect_b->w = 0x10;
            rect_a->w = 0x10;
            rect_b->h = 0xF0;
            rect_a->h = 0xF0;
            rect_a++;
            rect_b++;
        }
    case 1:
        if (Logo_cd_idle != 0) {
            Logo_cd_set_mode(0xC8);
            Logo_movie_state += 1;
    case 2:
            if (Logo_cd_wait_frames != 0) {
                Logo_cd_wait_frames -= 1;
                return;
            }
            Logo_cd_wait_frames = 0xFF;
            DecDCTReset(1);
            tries = 0;
            i = 0;
            Logo_movie_read_start(((LogoCmd *)Logo_cmd_head)->src);
            D_80059BC9 = 3;
            Logo_movie_on = 1;
            Logo_strip_read_idx = 0;
            *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 1;
            Logo_last_frame = ((LogoCmd *)Logo_cmd_head)->last_frame;
            do {
                Logo_cd_set_volume(i & 0xFF);
                i++;
            } while (i < 0x7F);
            invalid_mode = 0xFF;
            do {
                got_strip = Logo_strip_get(&strip, &header);
                tries++;
                if (got_strip != 0) {
                    goto found1;
                }
            } while (tries <= 0x3FFFFF);
            goto fail;
found1:
            DecDCTvlc((s32 *)strip, (u32 *)MEMMAP_PTR(LOGO_MDEC_BUF + (Logo_frame_parity << 16)));
            Logo_strip_release();
            Logo_movie_state += 1;
    case 3:
            tries = 0;
            max_tries = 0x3FFFFF;
            invalid_mode = 0xFF;
            do {
                got_strip = Logo_strip_get(&strip, &header);
                tries++;
                if (got_strip != 0) {
                    goto found2;
                }
            } while (tries <= max_tries);
fail:
            Logo_cd_errors |= 0x10;
            CdReadyCallback(NULL);
            CdReset(0);
            Logo_cd_mode = invalid_mode;
            Logo_movie_state = 0;
            return;
found2:
            if ((((LogoCmd *)Logo_cmd_head)->skip_mask & Logo_pad0.pad.edge.half[1]) ||
                header[2] == Logo_last_frame || (Logo_cd_errors | Logo_movie_stop_flag) != 0) {
                Logo_movie_state += 1;
            }
            Logo_decode_busy = 1;
            DecDCTReset(1);
            DecDCToutCallback(Logo_slice_done_cb);
            Logo_slice_count = 0;
            Logo_slice_dst = (u8 *)MEMMAP_PTR(Logo_frame_parity * 0x25800 + LOGO_FRAME_BUF);
            DecDCTin((u32 *)MEMMAP_PTR(LOGO_MDEC_BUF + (Logo_frame_parity << 16)), 0);
            DecDCTout(Logo_slice_dst, 0x780);
            Logo_frame_parity ^= 1;
            DecDCTvlc((s32 *)strip, (u32 *)MEMMAP_PTR(LOGO_MDEC_BUF + (Logo_frame_parity << 16)));
            Logo_strip_release();
            while (Logo_decode_busy != 0) {
            }
        }
        break;
    case 4:
        DecDCToutCallback(NULL);
        Logo_cd_stop();
        Logo_movie_state += 1;
        break;
    case 5:
        Logo_movie_on = 0;
        Logo_cmd_pop();
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
        break;
    }
}

/* The MDEC output callback: one slice of the frame has been decoded (Logo_slice_count counts them); the next one is requested until all twenty are in,
 * then Logo_decode_busy (the busy flag the movie player waits on) is cleared and the callback removed. */
void Logo_slice_done_cb(void) {
    Logo_slice_count += 1;
    Logo_slice_dst += 0x1E00;
    if (Logo_slice_count < 0x14) {
        DecDCTout(Logo_slice_dst, 0x780);
    } else {
        Logo_decode_busy = 0;
        DecDCToutCallback(0);
    }
}

/* Uploads the decoded movie frame to VRAM; Logo_main calls it every frame. While Logo_movie_on is set (Logo_movie_step sets it at
 * the movie's start, clears it at the end), LoadImage sends the twenty 16-pixel-wide slices of frame 1 - Logo_frame_parity of the two
 * in LOGO_FRAME_BUF (the one Logo_movie_step decoded last, before it toggled the parity) to the current display buffer's twenty
 * rectangles in Logo_slice_rects (scratchpad byte 0 picks the set). */
void Logo_movie_upload(void) {
    u32 slice_src;
    RECT *slice_rect;

    if (Logo_movie_on != 0) {
        s32 i = 0;
        s32 last_frame = 1; /* the second of the two frames; not const: the asm keeps it in its own register (const folds it) */

        slice_rect = Logo_slice_rects + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) * 20;
        slice_src = LOGO_FRAME_BUF;
        do {
            LoadImage(slice_rect++, (u8 *)MEMMAP_PTR((last_frame - Logo_frame_parity) * 0x25800 + slice_src));
            i++;
            slice_src += 0x1E00;
        } while (i < 20);
    }
}

typedef void (*LogoFn)(void);
extern LogoFn Logo_cmd_handlers[];

/* The CD command step, once per frame: if an error flag is set (Logo_cd_errors) it drops the current command, the CD callbacks and resets the drive;
 * then runs the handler of the head command, Logo_cmd_handlers[code]. */
void Logo_cd_step(void) {
    if (Logo_cd_errors != 0) {
        Logo_cmd_pop();
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    Logo_cmd_handlers[*Logo_cmd_head]();
}

/* Removes the head command of the queue Logo_cmd_queue: shifts the later records down one, ends the list, steps the tail back and resets the movie
 * player's state (Logo_movie_state) and the second flag D_80059C24. */
void Logo_cmd_pop(void) {
    s32 *rec = (s32 *)Logo_cmd_queue;

    if (*rec != 0) {
        do {
            rec[0] = rec[4];
            rec[1] = rec[5];
            rec[2] = rec[6];
            rec[3] = rec[7];
            rec += 4;
        } while (*rec != 0);
    }
    rec[4] = 0;
    D_80059C24 = 0;
    Logo_movie_state = 0;
    Logo_cmd_tail -= 1;
}

/* Sets the CD audio mixer so that both channels carry the CD at volume `vol` (left to left, right to right; no cross-feed). */
void Logo_cd_set_volume(u8 vol) {
    CdlATV atv;

    atv.val0 = vol;
    atv.val2 = vol;
    atv.val1 = 0;
    atv.val3 = 0;
    CdMix(&atv);
}

/* Stops the CD: fades its volume from 0x7F to 1 (Logo_cd_set_volume), clears the error flags and the ready callback, installs Logo_cd_sync_cb as the sync
 * callback and issues CdlPause. */
void Logo_cd_stop(void) {
    s32 vol;

    vol = 0x7F;
    do {
        Logo_cd_set_volume(vol);
        vol -= 1;
    } while (vol > 0);
    Logo_cd_errors = 0;
    CdReadyCallback(0);
    CdSyncCallback(Logo_cd_sync_cb);
    Logo_cd_control(9, NULL, Logo_cd_result);
}

/* The CdSync callback that Logo_cd_stop installs: removes itself; when the pause completed (result 2) the drive is marked idle (Logo_cd_idle = 1,
 * status Logo_cd_status = 0), otherwise the status byte becomes 0x80 and error flag 8 is set. */
void Logo_cd_sync_cb(u8 result_code, u8 *result) {
    CdSyncCallback(0);
    if (result_code == 2) {
        Logo_cd_idle = 1;
        Logo_cd_status = 0;
        return;
    }
    Logo_cd_status = 0x80;
    Logo_cd_errors |= 8;
}
