#include "common.h"
#include "gamedb.h"
#include "gamehelpers.h"
#include "taskrec.h"
#include "mojislot.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "memmap.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"
#include "psyq/libpc.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "psyq/libgpu.h"
#include "debugtext.h"
#include "stage_id.h"

/* One kernel-thread slot (PS1-layout, 0x80 bytes, four at THREAD_SLOTS); Thread_current_slot holds the address of the running
 * one. state: 0 free, 1 waiting val frames, 2 and 4 ready to run, 0x7F running. The first two fields are also how
 * Thread_yield_with_value hands a value to the scheduler. */
typedef struct {
    u16 state;      /* 0x00 */
    u16 val;        /* 0x02 */
    u8 pad4[4];
    u32 handle;     /* 0x08, the OpenTh handle */
    u32 tcb;        /* 0x0C, the thread's TCB */
    u32 sp;         /* 0x10 */
    u32 entry;      /* 0x14, the routine address a development loader reads in (Thread_load_slot_program, Thread_reload_current_program) */
    u8 pad18[4];
    u32 image;      /* 0x1C, where the loader puts the program */
    u8 pad20[0x24];
    u32 gp;         /* 0x44 */
    u8 pad48[0x28];
    u8 restore;     /* 0x70, set while the VSync callback is stopped */
    u8 pad71[0xF];
} ThreadSlot;
PS1_LAYOUT(ThreadSlot, 0x80);

/* A kernel thread control block (psx-spx, "BIOS Threads"; 0xC0 bytes each): the saved registers r0..r31 (gp is reg[28],
 * at 0x78), then epc, hi, lo, sr and cause. Thread_init_slots reads the BIOS gp and sets each slot's sr. CrashTcb, below,
 * is the same record for the crash screen, whose body tokens stay frozen (m7-tcbunify1). */
typedef struct {
    u32 status;     /* 0x00 */
    u32 mode;       /* 0x04 */
    u32 reg[32];    /* 0x08, r0..r31 */
    u32 epc;        /* 0x88 */
    u32 hi;         /* 0x8C */
    u32 lo;         /* 0x90 */
    u32 sr;         /* 0x94 */
    u32 cause;      /* 0x98 */
    u32 unused9C[9];
} Tcb;
PS1_LAYOUT(Tcb, 0xC0);
#if defined(VERSION_PC) && !defined(PS1_NO_GENERIC) /* the PC compile checks the offsets (offsetof via psyq/libgte.h's <stddef.h>); pc_check's parse pass has none */
STATIC_ASSERT(offsetof(Tcb, reg[28]) == 0x78, tcb_gp_at_0x78);
STATIC_ASSERT(offsetof(Tcb, epc) == 0x88, tcb_epc_at_0x88);
STATIC_ASSERT(offsetof(Tcb, sr) == 0x94, tcb_sr_at_0x94);
STATIC_ASSERT(offsetof(Tcb, cause) == 0x98, tcb_cause_at_0x98);
#endif

/* One pad's state (PS1-layout; the two instances at 0x800C0C00 and 0x800C0D68 are 0x168 apart, taken as the size). The
 * raw read is at +0..+7; Pad_update derives the rest each frame. */
typedef struct {
    u8 id;           /* 0x00, 0xFF = no pad */
    u8 info;         /* 0x01, high nibble = pad type */
    u16 raw;         /* 0x02, buttons, active low */
    u32 data;        /* 0x04, the stick/extra bytes */
    u8 pad08[0x1C];
    u8 type;         /* 0x24 */
    u8 flags;        /* 0x25 */
    u16 now;         /* 0x26, pressed buttons (active high) */
    union {
        struct {
            u16 prev;    /* 0x28, `now` of the previous frame */
            u16 pressed; /* 0x2A, went down this frame */
        } e;
        u32 clear;       /* the no-pad path clears both with one word store */
    } edge;
    u16 released;    /* 0x2C, went up this frame */
    u16 held;        /* 0x2E, buttons counted as held (Pad_double_tap_button) */
    u32 data2;       /* 0x30 */
    u8 pad34[2];
    u8 flag36;       /* 0x36 */
    u8 pad37;
    u8 state[6];     /* 0x38, per tracked button: 0 idle, 1 down, 2 released early */
    u8 pad3E[2];
    u8 count[6];     /* 0x40 */
    u8 pad46[0x168 - 0x46];
} PadState;
PS1_LAYOUT(PadState, 0x168);

extern u8 Pad_state_port1[], Pad_state_port2[]; /* two PadState; incomplete arrays keep absolute addressing */
void Pad_double_tap_update(PadState *pad);

void Pad_double_tap_button(PadState *pad, s32 mask, s32 i);

extern s32 Thread_reopen_pending;
extern u32 Thread_current_slot[]; /* one word, the address of a ThreadSlot; incomplete array keeps absolute addressing */
extern s32 Debug_trap_enabled; /* the debug flag; at gp itself */
extern GameDB Display_buffers[]; /* the two display buffers */
/* D1 amendment, user 2026-11-11 11:25 Q-F1: scalar display-buffer address,
 * reached absolutely through game.c absolute_externs. */
extern u32 D_80098934; /* the address of the buffer being filled */
extern u8 Frame_skip_put_env;
extern u32 D_80098158; /* a code address (the callback Thread_slots_run runs); PS1-layout, stored with PS1_FN_ADDR */
/* vsyncs since the last frame ended: the VSync callback Frame_vsync_cb adds 1, the frame loop waits on it and clears it. volatile because an
 * interrupt writes it; reached by lui/%lo: `absolute_externs` in config/compilers.yaml (D1 amendment, user 2026-11-11 small Q1). */
extern volatile s32 Frame_vsync_count;

/* The objects below lie outside the gp window or are read as full addresses by the original; unsized arrays keep that
 * addressing, no layout claim. */
extern s32 D_800D9BCC[], D_800D9BD0[];   /* both set from VSync(1) each frame */
extern volatile s32 Draw_sync_last; /* the last DrawSync(1) result; volatile only to order its store in Game_run_frame_loop (see the marker there) */
extern s32 Frame_skip_draw_otag[];                 /* nonzero: skip DrawOTag */
extern s32 Frame_prim_bank[];                 /* the row of Frame_prim_starts the frame takes (1 while a loading screen runs) */
extern u32 Frame_prim_starts[];                 /* rows of 8 bytes, two words each: the primitive area start per display buffer */
extern u32 Main_ordering_tables[], Player0_ordering_tables[], Player1_ordering_tables[]; /* ordering tables, ClearOTagR'd (two buffers each) */
void __main(void);
void Debug_install_crash_handler(void);
void Thread_open_slot(s32 slot_index, void (*entry)(void));
void Boot_run_task(void);
void Thread_slots_run(void);
void Cd_flush_marked_image_pages(void);
void Sound_frame_step(void);
void Cd_supervise(void);
void Debug_draw_text(void);
void Moji_run_windows(void);
void Screen_fx_step(void);
void Fade_draw_overlay(void);
void Stage_image_upload(void);
void Game_system_init(void);
void Pads_update(void);

/* Starts the boot thread, then runs one frame per configured VSync interval.
 * Submits the previous ordering table, samples the pads, clears the next buffer
 * and runs the thread tasks, sound, CD, text and screen effects in that order.
 * Then waits for the GPU and runs the fade and image updates. */
/* FAKEMATCH(volatile): Draw_sync_last is declared volatile only to order its DrawSync(1) store after the move of a0 (it is written only here and never read; refused 2026-11-11 11:25 Q-F3) */
void Game_run_frame_loop(void) {
    GameDB *db;
    u32 *row;
    s32 buf;
    u32 lim;
    u8 *vsync_lim;
    u8 *cur_buf;

    __main();
    if (Debug_trap_enabled == 0) {
        Debug_install_crash_handler();
    }
    Game_system_init();
    Thread_open_slot(0, Boot_run_task);
    vsync_lim = (u8 *)MEMMAP_PTR(SCRATCHPAD(1));
    cur_buf = (u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    for (;;) {
        PC_HOOK(frame);
        PC_HOOK(key_frame, Frame_prim_bank[0] || Frame_skip_draw_otag[0] || Frame_skip_put_env);
        /* wait until `scratchpad[1]` vsyncs have passed since the last frame */
        lim = *vsync_lim;
        do {
            PC_HOOK(idle, Frame_vsync_count < lim);
        } while (Frame_vsync_count < lim);
        Frame_vsync_count = 0;
        D_800D9BCC[0] = D_800D9BD0[0] = VSync(1);
        Draw_sync_last = DrawSync(1);
        DrawSync(0);
        ResetGraph(1);
        if (Frame_skip_put_env == 0) {
            PutDispEnv(PS1_P(GameDB, D_80098934));
            PutDrawEnv(&PS1_P(GameDB, D_80098934)->draw);
        }
        Cd_flush_marked_image_pages();
        if (Frame_skip_draw_otag[0] == 0) {
            DrawOTag(&PS1_P(GameDB, D_80098934)->ot[7]);
        }
        PC_HOOK(walked, Frame_skip_draw_otag[0] == 0);
        Pads_update();
        /* flip the buffer: the other display buffer and ordering tables are cleared and become current */
        buf = *cur_buf ^ 1;
        db = &Display_buffers[buf];
        *cur_buf = buf;
        D_80098934 = PS1_A(db);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)) = PS1_A(Main_ordering_tables + ((u32)buf << 12));
        ClearOTagR(db->ot, 8);
        ClearOTagR(Main_ordering_tables + (*cur_buf << 12), 0x1000);
        ClearOTagR(Player0_ordering_tables + (*cur_buf << 9), 0x200);
        ClearOTagR(Player1_ordering_tables + (*cur_buf << 9), 0x200);
        row = Frame_prim_starts + Frame_prim_bank[0] * 2;
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = row[*cur_buf];
        Thread_slots_run();
        PC_HOOK(cpu_threads);
        Sound_frame_step();
        Cd_supervise();
        Debug_draw_text();
        Moji_run_windows();
        Screen_fx_step();
        DrawSync(0);
        Fade_draw_overlay();
        Stage_image_upload();
        if (Debug_trap_enabled != 0) {
            /* Q-F2, user 2026-11-11 11:25: the original debug trap is break 1,0. */
            PS1_BREAK(1, 0);
        }
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) += 1;
    }
}

extern u8 D_800C0FC0[]; /* the third pad-sized block (cleared with the two pad states) */
extern u32 D_800C0C34[], D_800C0D9C[]; /* a pad state's word at +0x34 */
extern s32 D_800D9B00[], Frame_skip_scene_draw[], Frame_prim_bank[];
extern s16 Math_cos_table[]; /* the 64-entry cosine table (D_800BBCF8 the sine table), filled below */
void Cd_loader_init(void);
void Card_init(void);
void Sound_init(void);
void Game_display_setup(void);
void Thread_init_slots(void);
s32 Frame_vsync_cb(void);
void Debug_clear_text_queue(void);

/* The program's one-time start-up (Logo_system_init is its twin in the LOGO program): resets callbacks and starts the CD loader, resets the GPU and sets video mode 0 and the GTE offset (0xA0, 0x78) and screen distance 0x180, zeroes the three pad-sized blocks and starts the two pads (InitPAD, StartPAD), sets up the display buffers and the thread slots, installs the VSync callback and fills the 64-entry cosine and sine tables Math_cos_table / D_800BBCF8 (angle step 0x40 of 0x1000). */
void Game_system_init(void) {
    s32 angle;

    ResetCallback();
    Cd_loader_init();
    ResetGraph(3);
    Frame_skip_put_env = 1;
    SetVideoMode(0);
    InitGeom();
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x180);
    Memory_range_zero(Pad_state_port1, Pad_state_port1 + 0x4C8);
    Memory_range_zero(Pad_state_port2, Pad_state_port2 + 0x4C8);
    Memory_range_zero(D_800C0FC0, D_800C0FC0 + 0x4C8);
    InitPAD(Pad_state_port1, 8, Pad_state_port2, 8);
    D_800C0C34[0] = 0x4001;
    D_800C0D9C[0] = 0x4001;
    angle = 0;
    StartPAD();
    Card_init();
    Sound_init();
    ChangeClearPAD(0);
    Game_display_setup();
    Thread_init_slots();
    D_80098934 = PS1_A(Display_buffers);
    D_800D9B00[0] = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    VSyncCallback(Frame_vsync_cb);
    Frame_skip_scene_draw[0] = 0;
    Frame_prim_bank[0] = 0;
    do {
        Math_cos_table[angle >> 6] = rcos(angle);
        D_800BBCF8[angle >> 6] = rsin(angle);
        angle += 0x40;
    } while (angle < 0x1000);
    Debug_clear_text_queue();
}

void Game_buf_reset(GameDB *db);

/* Sets up the two 320 x 240 display buffers (Display_buffers): buffer 0 draws at y 0 and shows y 0x100, buffer 1 the reverse, then resets each
 * (Game_buf_reset). The compiler addresses all four environments from one register holding &Display_buffers[0].draw. */
void Game_display_setup(void) {
    SetDefDrawEnv(&Display_buffers[0].draw, 0, 0, 0x140, 0xF0);
    SetDefDispEnv(&Display_buffers[0].disp, 0, 0x100, 0x140, 0xF0);
    SetDefDrawEnv(&Display_buffers[1].draw, 0, 0x100, 0x140, 0xF0);
    SetDefDispEnv(&Display_buffers[1].disp, 0, 0, 0x140, 0xF0);
    Game_buf_reset(&Display_buffers[0]);
    Game_buf_reset(&Display_buffers[1]);
}

/* Empties the buffer's 8-entry ordering table, sets its display y to 0 and its drawing environment to clear to black (isbg 1, colour 0, dtd and dfe 0). */
void Game_buf_reset(GameDB *db) {
    ClearOTagR(db->ot, 8);
    db->disp.screen.y = 0;
    db->draw.dtd = 0;
    db->draw.dfe = 0;
    db->draw.isbg = 1;
    db->draw.r0 = 0;
    db->draw.g0 = 0;
    db->draw.b0 = 0;
}

/* Once a frame, derives a pad's state from its receive buffer: `type`, `now` (pressed buttons), `edge.e.pressed`, `released` and `data2`, then the double-tap bookkeeping (Pad_double_tap_update); a pad with id 0xFF (none) is cleared. Logo_pad_update is the same code. */
void Pad_update(PadState *pad) {
    u16 flag_bits; /* a u16 temporary is what steers the register choice */

    if (pad->id == 0xFF) {
        pad->type = 0xFF;
        pad->flags = 0;
        pad->now = 0;
        pad->data2 = 0;
        pad->edge.clear = 0;
        return;
    }
    pad->type = pad->info >> 4;
    pad->edge.e.prev = pad->now;
    pad->data2 = pad->data;
    pad->now = ~pad->raw;
    pad->edge.e.pressed = pad->now & ~pad->edge.e.prev;
    pad->released = pad->edge.e.prev & ~pad->now;
    Pad_double_tap_update(pad);
    if ((pad->flags & 3) == 1) {
        pad->flag36 = 1;
    }
    if ((pad->flags & 3) == 2) {
        pad->flag36 = 0;
    }
    flag_bits = ((pad->flags & 1) * 2) | (pad->flags & 0xFD);
    pad->flags = flag_bits;
}

/* Updates both pads (Pad_update). */
void Pads_update(void) {
    PC_HOOK(pads_update);
    Pad_update((PadState *)Pad_state_port1);
    Pad_update((PadState *)Pad_state_port2);
}

/* Runs the double-tap detection for six buttons: the masks 0x10, 0x40, 0x80, 0x20, 0x400 and 0x800 as slots 0..5. */
void Pad_double_tap_update(PadState *pad) {
    Pad_double_tap_button(pad, 0x10, 0);
    Pad_double_tap_button(pad, 0x40, 1);
    Pad_double_tap_button(pad, 0x80, 2);
    Pad_double_tap_button(pad, 0x20, 3);
    Pad_double_tap_button(pad, 0x400, 4);
    Pad_double_tap_button(pad, 0x800, 5);
}

/* Double-tap detection for the button `mask`, tracked in `slot`: a first press (state 0 to 1) starts the frame count; a second press (while it counts) sets state 2 and the button's bit in `held`; the next frame, or when the count passes 6 without a second press, the state returns to 0 and `held` loses the bit. */
void Pad_double_tap_button(PadState *pad, s32 mask, s32 slot) {
    if (!(pad->held & mask) && (pad->edge.e.pressed & mask) == mask) {
        pad->count[slot] = 0;
        if (pad->state[slot] == 0) {
            pad->state[slot] = 1;
            return;
        }
        pad->state[slot] = 2;
        pad->held |= mask;
    } else if (pad->state[slot] != 0) {
        if (pad->state[slot] == 2 || pad->count[slot]++ >= 6) {
            pad->state[slot] = 0;
            pad->held &= ~mask;
        }
    }
}

/* The callback installed by Game_system_init and restored after thread switches.
 * Increments the current frame's VSync count and returns a fresh read of it. */
s32 Frame_vsync_cb(void) {
    Frame_vsync_count += 1;
    return Frame_vsync_count;
}

extern u16 Pad_state_port1_now[], Pad_state_port2_now[]; /* `now` (+0x26) of the two PadState records at Pad_state_port1 and Pad_state_port2; [] keeps lui addressing (outside the gp window) */
/* Toggles the debug flag when pad 1 holds mask 0x0F00 and pad 2 holds mask 0x2000.
 * The caller of this pad chord check remains unknown. */
void Debug_toggle_trap_flag(void) {
    if ((Pad_state_port1_now[0] & 0xF00) == 0xF00 && (Pad_state_port2_now[0] & 0x2000) != 0) {
        Debug_trap_enabled ^= 1;
    }
}

typedef struct {
    u8 x, y, z, pad; /* text position: column (x 8 px), row, and the z field at bit 17 */
    u32 str;         /* PS1 address of the label (C1) */
} CrashRow;
PS1_LAYOUT(CrashRow, 8);
/* The 16 exception-code names as PS1 addresses (C1); a record so the table is copied to the frame as one block, as the original copies it. */
typedef struct {
    u32 name[16];
} CrashNames;
PS1_LAYOUT(CrashNames, 0x40);
/* The same kernel thread control block as Tcb, above, as the crash screen's frozen body spells it: reg[32..36] are
 * epc, hi, lo, sr and cause. Kept apart because tools/fakematch.py's body history admits only member renames ([P7]; m7-tcbunify1). */
typedef struct {
    u32 status;
    u32 mode;
    u32 reg[40];
    u32 system[6];
} CrashTcb;
PS1_LAYOUT(CrashTcb, 0xC0);
#define CRASH_TCB_EPC 32   /* reg[] index of the saved epc; hi, lo, sr and cause follow */
#define CRASH_TCB_CAUSE 36 /* reg[] index of the saved cause */
extern CrashRow Debug_crash_register_labels[]; /* the 37 fixed labels of the register page */
extern CrashRow Debug_crash_header_rows[]; /* the title row, then the two break-code messages (0x1C00, 0x1800) */
extern u8 Debug_crash_hex_format[]; /* "%08x" */
extern u16 Pad_state_port2_edge[];      /* pad bits of the second PadState record (Pad_state_port2 + 0x2A): bit 0 pages, bit 0x1000 toggles */
extern s8 Debug_text_page[];
extern CrashNames Debug_exception_name_table[];      /* one record: the 16 PS1 addresses of the exception-code names */
void func_80020A40(void);
void Debug_move_memory_cursor(u32 *cursor);
void Debug_mem_view_draw(u32 addr, u32 mode);

#define CRASH_POS(r) (((u32)(r).x << 3) | ((u32)(r).y << 12) | ((u32)(r).z << 17))
#define CRASH_EXC_CODE(cause) (((cause) >> 2) & 0xF) /* the exception code field of the cause register */

/* The crash screen, handler of event 0xF0000010: copies the 16 exception-code names and the faulting thread's TCB, resets both display
 * buffers, then loops forever drawing the register page (cause, EPC, registers) or, on pages 1-3, a memory dump; pad bit 0 turns the
 * page, bit 0x1000 switches the dump between RAM and scratchpad. Test src/pc/functest/Debug_draw_crash_screen.c; PC_HOOK(frame) at the
 * loop top is the PC build's bounded exit (empty on PS1); the TCB and frame buffers are reached as PS1 addresses (C1). */
/* FAKEMATCH(carry-temp, edited body): the title row's position is computed into `pos` and the exception name read into `name` before the unrelated Debug_text_page store and both are passed after it; `pos` only orders the loop's hoisted addresses (the asm reads the row's bytes after the store), so carry Q2 does not cover it (refused 2026-11-02, [M15]; fableswarm2 W3) */
s32 Debug_draw_crash_screen(void) {
    CrashNames names = Debug_exception_name_table[0];
    u32 cursors[2];
    CrashTcb regs;
    CrashTcb *tcb;
    u32 cause, epc, region, page, pad, num, i;
    s32 buf;
    GameDB *db;
    u32 pos, name;

    tcb = PS1_P(CrashTcb, *PS1_P(u32, *PS1_KUSEG_P(u32, PS1_KVAR_PCB)));
    regs = *tcb;
    cause = tcb->reg[CRASH_TCB_CAUSE];
    epc = tcb->reg[CRASH_TCB_EPC];
    ExitCriticalSection();
    page = region = 0;
    cursors[0] = PS1_KSEG0_BASE;
    cursors[1] = PS1_SCRATCH_BASE;
    Display_buffers[0].draw.ofs[1] = 0;
    Display_buffers[0].draw.clip.y = 0;
    Display_buffers[0].disp.disp.y = 0x100;
    Display_buffers[0].draw.isbg = 1;
    Display_buffers[0].draw.dtd = 0;
    Display_buffers[0].draw.dfe = 1;
    Display_buffers[1].draw.ofs[1] = 0x100;
    Display_buffers[1].draw.clip.y = 0x100;
    Display_buffers[1].disp.disp.y = 0;
    Display_buffers[1].draw.isbg = 1;
    Display_buffers[1].draw.dtd = 0;
    Display_buffers[1].draw.dfe = 1;
    Frame_skip_scene_draw[0] = 0;
    func_80020A40();
    for (;;) {
        PC_HOOK(frame);
        VSync(0);
        PutDispEnv(&PS1_P(GameDB, D_80098934)->disp); /* the asm reloads D_80098934 for each call */
        PutDrawEnv(&PS1_P(GameDB, D_80098934)->draw);
        DrawOTag(&PS1_P(GameDB, D_80098934)->ot[7]);
        Pads_update();
        /* flip the buffer, as Game_run_frame_loop does */
        buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) ^ 1;
        db = &Display_buffers[buf];
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = buf;
        D_80098934 = PS1_A(db);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)) = PS1_A(Main_ordering_tables + ((u32)buf << 12));
        ClearOTagR(db->ot, 8);
        ClearOTagR(Main_ordering_tables + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 12), 0x1000);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = CRASH_PRIM_BUF + ((u32)*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 17);
        Debug_draw_text();
        pos = CRASH_POS(Debug_crash_header_rows[0]);
        name = names.name[CRASH_EXC_CODE(cause)];
        Debug_text_page[0] = 0;
        Debug_text_append(pos, PS1_P(u8, Debug_crash_header_rows[0].str), (s32)name);
        pad = Pad_state_port2_edge[0];
        if (pad & 1) {
            page = (page + 1) & 3;
        }
        if (pad & 0x1000) {
            region ^= 1;
        }
        if (page == 0) {
            if (CRASH_EXC_CODE(cause) == 9) { /* break: the code field of the instruction at epc */
                num = *PS1_P(u32, epc) >> 6;
                switch (num) {
                case 0x1C00:
                    Debug_text_append(CRASH_POS(Debug_crash_header_rows[1]), PS1_P(u8, Debug_crash_header_rows[1].str));
                    break;
                case 0x1800:
                    Debug_text_append(CRASH_POS(Debug_crash_header_rows[2]), PS1_P(u8, Debug_crash_header_rows[2].str));
                    break;
                default:
                    Debug_text_append(0x3010, Debug_crash_hex_format, (s32)num);
                    break;
                }
            }
            Debug_text_append(0x20B0, Debug_crash_hex_format, (s32)epc);
            for (i = 0; i < 37; i++) {
                Debug_text_append(CRASH_POS(Debug_crash_register_labels[i]), PS1_P(u8, Debug_crash_register_labels[i].str));
            }
            for (i = 0, num = 0; i < 32; i++) { /* r0..r31: 20 rows in the first column, the rest in the second */
                if (i >= 20) {
                    num = 1;
                }
                Debug_text_append(((num * 20 + 7) << 3) | ((i - num * 20 + 4) << 12), Debug_crash_hex_format, (s32)regs.reg[i]);
            }
            /* epc, hi, lo, sr, cause */
            Debug_text_append(0x100D8, Debug_crash_hex_format, (s32)regs.reg[CRASH_TCB_EPC]);
            Debug_text_append(0x110D8, Debug_crash_hex_format, (s32)regs.reg[CRASH_TCB_EPC + 1]);
            Debug_text_append(0x120D8, Debug_crash_hex_format, (s32)regs.reg[CRASH_TCB_EPC + 2]);
            Debug_text_append(0x130D8, Debug_crash_hex_format, (s32)regs.reg[CRASH_TCB_EPC + 3]);
            Debug_text_append(0x140D8, Debug_crash_hex_format, (s32)regs.reg[CRASH_TCB_EPC + 4]);
        } else {
            Debug_move_memory_cursor(&cursors[region]);
            Debug_mem_view_draw(cursors[region], page - 1);
        }
    }
}

extern s32 Debug_exception_event_handle;
s32 Debug_draw_crash_screen(void);

/* Installs the crash report handler when the main frame entry sees a zero debug flag.
 * Registers and enables event 0xF0000010 in a critical section, saving the handle in Debug_exception_event_handle. */
void Debug_install_crash_handler(void) {
    EnterCriticalSection();
    Debug_exception_event_handle = OpenEvent(0xF0000010, 0x1000, 0x1000, Debug_draw_crash_screen);
    EnableEvent(Debug_exception_event_handle);
    ExitCriticalSection();
}

/* Moves the crash viewer's cursor by 8, 128, 2048 or 32768 bytes using controller 2.
 * Up subtracts and down adds. Restore the old address if the move leaves
 * the selected RAM or scratchpad viewing range. */
void Debug_move_memory_cursor(u32 *cursor) {
    u32 saved_address = *cursor;
    u32 step = 1;
    if (Pad_state_port2_now[0] & 0x8000) { step = 0x10; }
    if (Pad_state_port2_now[0] & 0x4000) { step = 0x100; }
    if (Pad_state_port2_now[0] & 0x2000) { step = 0x1000; }
    if (Pad_state_port2_now[0] & 0x10) { *cursor = saved_address - (step << 3); }
    if (Pad_state_port2_now[0] & 0x40) { *cursor += step << 3; }
    if (saved_address >= PS1_KSEG0_BASE) {
        if (*cursor >= PS1_KSEG0_BASE) { if (*cursor <= PS1_KSEG0_CURSOR_LIMIT) { return; } }
    } else {
        if (*cursor >= PS1_SCRATCH_BASE) { if (*cursor <= PS1_SCRATCH_CURSOR_LIMIT) { return; } }
    }
    *cursor = saved_address;
}

extern s8 Debug_text_page[]; /* unsized, as in collide_moji_hud.c and island_map_debug.c */
extern u8 Debug_memory_word_row_format[]; /* unsized: its address is an argument (the word-row format) */
extern u8 Debug_memory_halfword_row_format[]; /* the halfword-row format */

/* Memory-viewer dump: clears Debug_text_page, then prints 16 rows of 8 bytes from the PS1 address addr at positions 0x5010, 0x6010, ...
 * (one text line per row): mode 0 as two words, mode 1 as four halfwords, mode 2 as eight bytes; any
 * other mode prints nothing. Only Debug_draw_crash_screen (the 0xF0000010 event handler, byte-identical since m7-fableswarm2) calls it. */
void Debug_mem_view_draw(u32 addr, u32 mode) {
    u32 row;

    Debug_text_page[0] = 0;
    switch (mode) {
    case 0:
        for (row = 0; row < 16; row++) {
            u32 *words = PS1_P(u32, addr + row * 8);
            Debug_text_append((0x5000 + row * 0x1000) | 0x10, Debug_memory_word_row_format, (s32)(addr + row * 8),
                          (s32)words[0], (s32)words[1]);
        }
        break;
    case 1:
        for (row = 0; row < 16; row++) {
            u16 *halves = PS1_P(u16, addr + row * 8);
            Debug_text_append((0x5000 + row * 0x1000) | 0x10, Debug_memory_halfword_row_format, (s32)(addr + row * 8),
                          halves[0], halves[1], halves[2], halves[3]);
        }
        break;
    case 2:
        for (row = 0; row < 16; row++) {
            u8 *bytes = PS1_P(u8, addr + row * 8);
            /* PS1-layout: the row's bytes 0..7 */
            Debug_text_append((0x5000 + row * 0x1000) | 0x10, (const u8 *)"%08x %02x %02x %02x %02x %02x %02x %02x %02x",
                          (s32)(addr + row * 8), bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7]);
        }
        break;
    }
}

extern u32 Thread_routine_defaults[]; /* the nine thread routine words (code addresses), copied verbatim into THREAD_ROUTINES */

/* Initializes all four thread slots and their BIOS TCB status words. Each gets its own stack and the BIOS gp.
 * Copies nine routine addresses to THREAD_ROUTINES and makes slot 0 current. */
void Thread_init_slots(void) {
    /* The asm holds 0x100 (BIOS kernel variable table base) in $t2 ahead of the loop and loads 0x110 as kvars[4] (0x10($t2)). */
    u32 *kvars = PS1_KUSEG_P(u32, PS1_KVAR_TCB - 0x10);
    s32 i;
    u32 gp = PS1_P(Tcb, *PS1_KUSEG_P(u32, PS1_KVAR_TCB))->reg[28]; /* the BIOS thread's gp */
    u32 *routine_dst;

    for (i = 0; i < 4; i++) {
        ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].state = 0;
        /* Carry Q1: kvars[4] is loaded before the sp/gp stores (may-alias u32 load/store in cc1); (i * 3 + 3) << 6 is (i + 1) * sizeof(Tcb). */
        ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].tcb = kvars[4] + ((i * 3 + 3) << 6);
        ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].sp = THREAD_STACKS + i * 0x400;
        ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].gp = gp;
        PS1_P(Tcb, ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].tcb)->sr = 0x40000404;
        ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[i].restore = 0;
    }
    routine_dst = (u32 *)MEMMAP_PTR(THREAD_ROUTINES);
    for (i = 0; i < 9; i++) {
        *routine_dst++ = Thread_routine_defaults[i];
    }
    Thread_current_slot[0] = THREAD_SLOTS;
}

typedef void ThreadFn(void);

#define CURRENT_SLOT_WORD (*(u32 *)MEMMAP_PTR(THREAD_CURRENT))
#define SLOT_NOW() PS1_P(ThreadSlot, CURRENT_SLOT_WORD)

/* One pass over the four thread slots: run each one that is ready (state 2, 4 or 0x7F) or whose wait is over
 * (state 1 counts val down). After a slot ran, a pending restore re-installs the VSync callback, and a pending
 * reopen request (Thread_reopen_pending, from Thread_request_reopen) closes the slot's thread and opens it again on D_80098158.
 * The running-slot word is reached through its address (CURRENT_SLOT_WORD) at every use but the first two (other forms: 28 differing lines). */
void Thread_slots_run(void) {
    Thread_current_slot[0] = THREAD_SLOTS;
    do {
        {
            ThreadSlot *slot = PS1_P(ThreadSlot, Thread_current_slot[0]);
            s16 frames_left; /* the countdown is tested as a halfword: asm `sll 16; bnez` after `lhu; addiu -1; sh` (no `andi 0xffff`); as s32: 6 more differing lines, 392 vs 400 B */

            switch (slot->state) {
            case 1:
                frames_left = slot->val - 1;
                slot->val = frames_left;
                if (frames_left != 0) {
                    goto next;
                }
                break;
            case 2:
            case 4:
            case 0x7F:
                break;
            default:
                goto next;
            }
        }
        if (SLOT_NOW()->restore != 0) {
            StopCallback();
        }
        {
            ThreadSlot *slot = SLOT_NOW();

            slot->state = 0x7F;
            ChangeTh(slot->handle);
        }
        if (SLOT_NOW()->restore != 0) {
            ResetCallback();
            VSyncCallback(Frame_vsync_cb);
            SLOT_NOW()->restore = 0;
        }
        if (Thread_reopen_pending != 0) {
            Thread_reopen_pending = 0;
            EnterCriticalSection();
            CloseTh(SLOT_NOW()->handle);
            SLOT_NOW()->handle = OpenTh(PS1_FN(ThreadFn, D_80098158), SLOT_NOW()->sp, SLOT_NOW()->gp);
            ExitCriticalSection();
        }
    next:
        CURRENT_SLOT_WORD += sizeof(ThreadSlot);
    } while (CURRENT_SLOT_WORD <= THREAD_SLOTS_LAST_BYTE);
}
#undef SLOT_NOW

/* Open the entry routine with the selected slot’s stack and GP, then mark the slot ready.
 * MATCHING (m7-farmperm3, a farm permuter best of score 30): the slot address is computed again at each of the four uses (a local holding it is 13 differing lines). */
#define SLOT_AT(i) ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + (i))
void Thread_open_slot(s32 slot_index, void (*entry)(void)) {
    EnterCriticalSection();
    SLOT_AT(slot_index)->handle = OpenTh(entry, SLOT_AT(slot_index)->sp, SLOT_AT(slot_index)->gp);
    ExitCriticalSection();
    SLOT_AT(slot_index)->state = 2;
}
#undef SLOT_AT

/* Passes a value back to the main thread through the running slot.
 * Marks the slot as yielded and switches to the main thread. */
void Thread_yield_with_value(s16 value) {
    ThreadSlot *slot = PS1_P(ThreadSlot, Thread_current_slot[0]);

    slot->val = value;
    slot->state = 1;
    ChangeTh(TH_HANDLE(0));
}

/* Ends the running thread: frees its slot, closes its thread (critical section around the kernel call) and switches to the main thread. */
void Thread_exit(void) {
    u32 *curp = (u32 *)MEMMAP_PTR(THREAD_CURRENT);

    PS1_P(ThreadSlot, *curp)->state = 0;
    EnterCriticalSection();
    CloseTh(PS1_P(ThreadSlot, *curp)->handle);
    ExitCriticalSection();
    ChangeTh(TH_HANDLE(0));
}

/* Closes the thread in the selected slot. Marks the slot free before calling the BIOS in a critical section. */
void Thread_close_slot(s32 slot_index) {
    ThreadSlot *slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + slot_index;

    slot->state = 0;
    EnterCriticalSection();
    CloseTh(slot->handle);
    ExitCriticalSection();
}

/* Hand a replacement entry to Thread_slots_run and yield to the main
 * thread. Thread_slots_run consumes the flag and reopens the running slot
 * at the saved PS1 code address. Title and game transitions use this. */
void Thread_request_reopen(void (*entry)(void)) {
    D_80098158 = PS1_FN_ADDR(entry); /* a code address: the R4 table's PS1 address of the native function (PS1: the address itself) */
    Thread_reopen_pending = 1;
    ChangeTh(TH_HANDLE(0));
}

/* Sets mask 0x40 on the selected slot's state via thread routine 5.
 * States 1, 2 and 4 then fall through to the skip path in Thread_slots_run. */
void Thread_set_slot_flag_40(s32 slot_index) {
    ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[slot_index].state |= 0x40;
}

/* Clears mask 0x40 on the selected slot's state via thread routine 6. */
void Thread_clear_slot_flag_40(s32 slot_index) {
    ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[slot_index].state &= 0xFFBF;
}

typedef void LoadedFn(void);

/* Opens a development program and reads its entry and metadata into the chosen thread slot.
 * Reads 0x7B4 bytes at the image base, then reads 0x800-byte blocks starting again at that base.
 * Closes the file, flushes the cache and starts the slot at the loaded entry. */
void Thread_load_slot_program(s32 slot_index, char *filename) {
    u8 header[0x10];
    s32 file;
    ThreadSlot *slot;
    u8 *image;

    file = PCopen(filename, 0, 0);
    PCread(file, header, 0x10);
    slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + slot_index;
    PCread(file, PS1_P(u8, THREAD_SLOTS) + slot_index * 0x80 + 0x14, 0x3C); /* PS1-layout: the read spans the fields from +0x14 (as Thread_reload_current_program; &slot->entry gives a 232-byte version) */
    PCread(file, PS1_P(void, slot->image), 0x7B4);
    image = PS1_P(u8, slot->image); /* read again, not cached in a local with the first read's pointer: the plain form (one local for both) is 220 B against 228, 5 lines differing */
    while (PCread(file, image, 0x800) == 0x800) {
        image += 0x800;
    }
    PCclose(file);
    FlushCache();
    Thread_open_slot(slot_index, PS1_FN(LoadedFn, ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + slot_index)->entry));
}

/* Reads a development program into the running thread. Copies 0x3C bytes of metadata to slot +0x14.
 * Reads 0x7B4 bytes at the image base, then reads 0x800-byte blocks starting again at that base.
 * Flushes the code cache and requests a thread reopen at the loaded entry. */
void Thread_reload_current_program(char *filename) {
    u8 header[0x10];
    s32 file;
    u32 *current_slot_address;
    u8 *image;

    file = PCopen(filename, 0, 0);
    PCread(file, header, 0x10);
    current_slot_address = (u32 *)MEMMAP_PTR(THREAD_CURRENT);
    PCread(file, PS1_P(u8, *current_slot_address) + 0x14, 0x3C); /* PS1-layout: the read spans the fields from +0x14 */
    PCread(file, PS1_P(void, PS1_P(ThreadSlot, *current_slot_address)->image), 0x7B4);
    image = PS1_P(u8, PS1_P(ThreadSlot, *current_slot_address)->image);
    while (PCread(file, image, 0x800) == 0x800) {
        image += 0x800;
    }
    PCclose(file);
    FlushCache();
    Thread_request_reopen(PS1_FN(LoadedFn, PS1_P(ThreadSlot, Thread_current_slot[0])->entry));
}

/* The running thread's slot seen as the original clears it (PS1-layout): eight halfwords from +0x60 and sixteen bytes from +0x71 (the last byte is
 * the first of the next slot, so the view is one byte longer than ThreadSlot, padded to 0x82). */
typedef struct {
    u8 pad0[0x60];
    u16 hw[8];
    u8 pad70;
    u8 bytes[16];
} ThreadSlotClear;
PS1_LAYOUT(ThreadSlotClear, 0x82);

/* Clears eight halfwords from +0x60 and sixteen bytes from +0x71 of the thread slot whose address Thread_current_slot holds (the running thread's). Which fields
 * they are is not known. No caller in main, LOGO or the overlays (no jal and no linked word). */
void Thread_clear_slot_tail(void) {
    u32 *p, *q;
    s32 i;

    for (i = 0, p = (u32 *)MEMMAP_PTR(THREAD_CURRENT); i < 8; i++) {
        PS1_P(ThreadSlotClear, *p)->hw[i] = 0;
    }
    for (i = 0, q = (u32 *)MEMMAP_PTR(THREAD_CURRENT); i < 16; i++) {
        PS1_P(ThreadSlotClear, *q)->bytes[i] = 0;
    }
}

/* The body of task 0, installed by Game_run_frame_loop before its frame loop: clears the two-byte record
 * Boot_task_state (TaskStateRec, include/taskrec.h: state +0, sub-step +1), then each frame calls the handler
 * that the state byte selects from Boot_task_handlers (Boot_init_task, Boot_start_title_task (title), Boot_idle_task_state),
 * passing it the record, and yields (Thread_yield_with_value(1)). It never returns; the handlers step `state` and `sub` themselves. */
typedef void TaskStateFn(TaskStateRec *rec);
extern TaskStateRec Boot_task_state[1]; /* addressed by lui/%lo, not $gp: `absolute_externs` in config/compilers.yaml (D1) */
extern u32 Boot_task_handlers[]; /* per state: PS1 code address of its handler */

void Boot_run_task(void) {
    Boot_task_state[0].state = 0;
    Boot_task_state[0].sub = 0;
    for (;;) {
        PS1_FN(TaskStateFn, Boot_task_handlers[Boot_task_state[0].state])(Boot_task_state);
        Thread_yield_with_value(1);
    }
}
/* MATCHING (m7-swfix19; was FUNCTIONAL): the length byte is stored through the indexed element before `black_tile` takes its address (reduced by hand
 * from a 15-min farm permuter hit). The old note had the bias the wrong way round: it is our pointer form that cc1 biases by 0xE, not the original's. */
extern DR_MODE Fade_overlay_draw_modes[]; /* two draw-mode packets, then the two TILEs below (incomplete arrays keep absolute addressing) */
extern TILE Fade_overlay_tiles[];
extern s32 D_800C1B20[], Game_clear_frames[];
extern u16 Game_clear_count[];
extern s16 Game_ending_flag[], Game_sound_last_headwear[], Game_sound_last_mode[], Game_sound_last_slot[], D_800C1B86[];
extern u8 Game_aim_pitch_button_select[], Game_sound_mono[], Game_map_marker_hidden[];
extern s8 Game_stage_mode[]; /* Game_work's mode byte (signed, as in the other main files) */
void Moji_work_reset(void);
void Card_clear_screen_work(void);
void Cd_enqueue_6(s32 file);

/* The boot task's first state: build the two full-screen black TILE packets (and the draw-mode packets before them),
 * clear the stage state, queue the first CD request and step the task record's state byte. */
void Boot_init_task(TaskStateRec *rec) {
    u32 buffer_index;

    SetDispMask(1);
    for (buffer_index = 0; buffer_index < 2; buffer_index++) {
        TILE *black_tile;

        setlen(&Fade_overlay_tiles[buffer_index], 3); /* codegen: through black_tile (as the stores below): cc1 walks a pointer biased to black_tile->h, 28 differing lines, 360 vs 364 B */
        black_tile = &Fade_overlay_tiles[buffer_index];
        setcode(black_tile, 0x62);
        black_tile->w = 0x140;
        black_tile->x0 = 0;
        black_tile->y0 = 0;
        black_tile->h = 0xF0;
        SetDrawMode(&Fade_overlay_draw_modes[buffer_index], 0, 0, GetTPage(2, 2, 0, 0), 0);
    }
    Screen_fx_clear_slots();
    Moji_work_reset();
    Card_clear_screen_work();
    Cd_enqueue_6(0x1D);
    Game_stage_mode[0] = 1;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    D_800C1B20[0] = 0;
    Game_clear_frames[0] = 0;
    Game_clear_count[0] = 0;
    Game_ending_flag[0] = 0;
    Game_pad_mask_selection[0] = 0;
    Game_aim_pitch_button_select[0] = 0;
    Game_sound_mono[0] = 0;
    Game_map_marker_hidden[0] = 0;
    Game_sound_last_headwear[0] = -1;
    Game_sound_last_mode[0] = -1;
    Game_sound_last_slot[0] = -1;
    D_800C1B86[0] = -1;
    rec->state++;
}

void Title_run_task(void);

/* Boot state 1 ignores the boot record and clears the entire title record,
 * so Title_run_task starts in state 0 at substep 0.
 * Thread_request_reopen restarts the calling slot at Title_run_task. */
void Boot_start_title_task(TaskStateRec *unused) {
    PS1_SET_BYTE_QUAD(Title_task_rec.b.state, Title_task_rec.b.sub, Title_task_rec.b.f02, Title_task_rec.b.stage_toggle, 0, 0, 0, 0);
    Title_task_rec.b.f04 = 0;
    Title_task_rec.b.f08 = 0;
    Thread_request_reopen(Title_run_task);
}

/* Leaves boot task state 2 idle until the dispatcher yields. */
void Boot_idle_task_state(TaskStateRec *unused) {
}

extern s8 Game_stage[], D_800C1B61[], D_800C1B62[], D_800C1B92[];
extern u8 Game_pending_chapter[];
void Game_run_main_task(void);

extern u32 Title_state_handlers[];     /* per state: PS1 code address of its handler */
extern s32 D_80098AB4[];     /* incomplete arrays: the original addresses these two absolutely (lui), as scalars this -G32 file goes gp-relative */
extern s16 Fade_overlay_enable[];
extern s16 Fade_timer[]; /* the fade-in countdown the title states wait on (also below) */
/* beyond the gp window: scalars would be gp-relative and fail to link, so these stay incomplete arrays (linking only, not a layout claim) */
extern u16 Pad_state_port1_edge[];
void Hud_reset_work(void);
void Cd_yield_until_idle(s32 unused_mode);
void Music_request_area_sequence(void);
void Player_clear_request(void);
void Title_copy_image_blocks(void);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Pool_flush_pending_frees(void);

typedef void TaskFn(u8 *r);

/* Enter the title mode, reset the HUD and queue the title's CD requests.
 * Run one Title_state_handlers entry per frame and yield. A confirm press
 * in state 2 opens the menu, with its initial step selected by the fade.
 * MATCHING (m7-swfix20; was FUNCTIONAL): the C unchanged but for D_80098AB4 and Fade_overlay_enable as incomplete arrays (8 differing lines as
 * scalars, the two gp-relative accesses; every main file declares Fade_overlay_enable so since m7-swfix21). */
void Title_run_task(void) {
    TaskRec *task = &Title_task_rec;
    PC_HOOK(timer_quit);

    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    D_80098AB4[0] = 0;
    D_800C1B62[0] = 0;
    Game_pending_chapter[0] = 0;
    D_800C1B92[0] = 0;
    Hud_reset_work();
    Cd_enqueue_6(0x14);
    Cd_yield_until_idle(1);
    Music_request_area_sequence();
    Moji_work_stop_all();
    Player_clear_request();
    Screen_fx_clear_slots();
    Title_copy_image_blocks();
    for (;;) {
        if (task->b.state == 2 && (Pad_state_port1_edge[0] & 0x4008)) {
            Sound_queue_command(0x82, 1, 0);
            if (Fade_timer[0] > 0 || (Fade_timer[0] == 0 && Fade_overlay_enable[0] == 0)) {
                task->b.sub = 1;
            } else {
                task->b.sub = 0;
            }
            task->b.state = 4;
        }
        PS1_FN(TaskFn, Title_state_handlers[task->b.state])((u8 *)task);
        Pool_flush_pending_frees();
        Thread_yield_with_value(1);
    }
}

/* Title task kind 0 toggles byte 3 and selects stage 1 or 7. It clears the
 * stage sub-index, sets the transition byte to -0x80 and restarts the main task. */
/* Keep the sub-index clear in each complete stage-selection arm (11-02 ruling).
 * Sharing it after the branch gives 10 differing lines; this form is 100 B. */
void Title_toggle_stage(u8 *task) {
    task[3] ^= 1; /* PS1-layout */
    if (task[3] != 0) { /* PS1-layout */
        Game_stage[0] = STAGE_TITLE;
        D_800C1B61[0] = 0;
    } else {
        Game_stage[0] = STAGE_ATTRACT_DEMO;
        D_800C1B61[0] = 0;
    }
    D_800C1B92[0] = -0x80;
    Thread_request_reopen(Game_run_main_task);
}

extern u8 Title_scene_kind_handlers[], Title_scene_environment[], D_800808D0[]; /* the first scene's data tables (extents unknown) */
void Pool_reset_actor_pools(s32 with_players);
void Fog_first_setup(void);
void Stage_reset_low_work(void);
void Scene_apply_environment(u8 *a, u8 *b);
void Title_step_scene_objects(u8 *task);

/* Starts the title backdrop: step 0 (once Fade_timer is 0) resets the actor pools and the scratchpad state and installs the scene's tables,
 * step 1 starts the scene (kind 2). The step is the byte at +1.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Title_start_scene(u8 *task) {
    /* the step is read as a signed byte: without the (s8) cast, 1 differing line (formlint) */
    switch ((s8)task[1]) { /* PS1-layout */
    case 0:
        if (Fade_timer[0] == 0) {
            Frame_skip_draw_otag[0] = 1;
            Frame_prim_bank[0] = 0;
            Pool_reset_actor_pools(1);
            Fog_first_setup();
            Stage_reset_low_work();
            Scene_apply_environment(D_800808D0, Title_scene_environment);
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(Title_scene_kind_handlers);
            task[1]++; /* PS1-layout */
        }
        break;
    case 1:
        Frame_skip_draw_otag[0] = 0;
        *(s16 *)(task + 0xA) = 0; /* PS1-layout */
        Title_step_scene_objects(task);
        Fade_start_task(2);
        task[0] = 2; /* PS1-layout */
        task[1] = 1; /* PS1-layout */
        break;
    }
}

void Title_draw_backdrop(void);
void Title_draw_lower_quads(void);
void Title_advance_kind_after_fade(u8 *task);
void Title_advance_step_after_fade(u8 *task);

/* The title backdrop's fade-in, hold and fade-out step: step 0 waits for Fade_timer to be 0, steps 1, 2 and 4 run the shared updates, step 3 counts
 * the hold timer (u16 at +4, 0x384 frames) down and moves on. The step is the byte at +1.
 * MATCHING (m7-farmperm3: the farm permuter's base score was 0, and the object's jump table is placed as the original's; make check proves the rodata). */
void Title_step_scene_hold(u8 *task) {
    u32 hold_left;

    switch (((TaskRec *)task)->b.sub) {
    case 0:
        if (Fade_timer[0] != 0) {
            break;
        }
        Fade_start_task(2);
        task[1]++; /* PS1-layout */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        *(u16 *)(task + 4) = 0x384; /* PS1-layout */
        task[1]++; /* PS1-layout */
        Title_draw_backdrop();
        break;
    case 2:
        Title_draw_backdrop();
        Title_advance_step_after_fade(task);
        break;
    case 3:
        Title_draw_backdrop();
        Title_draw_lower_quads();
        hold_left = *(u16 *)(task + 4) - 1; /* PS1-layout */
        *(u16 *)(task + 4) = hold_left; /* PS1-layout */
        if ((hold_left << 16) == 0) {
            task[1]++; /* PS1-layout */
            Fade_start_task(10);
        }
        break;
    case 4:
        Moji_work_stop_all();
        Title_draw_backdrop();
        Title_advance_kind_after_fade(task);
        break;
    }
}

extern u8 Title_scene_camera_eye[], Title_scene_camera_target[]; /* linked four-word camera vectors */
extern u32 Main_ordering_tables[]; /* the big ordering tables, 0x1000 words each (two buffers) */
void Stack_switch_scratchpad(void);
void Stack_restore_scratchpad(void);
void Actor_step_pool_20(void);
void Camera_aim_at_target(s32 *eye, s32 *target);
void Model_draw_jointed_pools(void);

/* Per-frame set-up of the title scene: runs the shared update calls, then links the big ordering table of the current buffer (the one
 * the scratchpad byte 0 selects; 0x1000 words each) behind slot 4 of the buffer's small table, so the small table's chain continues
 * through it. The tail is support Support_draw_frame's (and Game_step_frame's): first and last word of the buffer's table. */
void Title_update_scene_frame(void) {
    u32 buffer_index;
    GameDB *db;

    Stack_switch_scratchpad();
    Title_step_scene_objects((u8 *)&Title_task_rec); /* the TaskRec above */
    Actor_step_pool_20();
    Camera_aim_at_target((s32 *)Title_scene_camera_eye, (s32 *)Title_scene_camera_target); /* PS1-layout: view uses the first three words of each vector */
    Stack_restore_scratchpad();
    Model_draw_jointed_pools();
    buffer_index = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    db = PS1_P(GameDB, D_80098934);
    addPrims(&db->ot[4], (Main_ordering_tables + buffer_index * 0x1000 + 0x1000) - 1, Main_ordering_tables + buffer_index * 0x1000);
}

/* Clears the task kind and step so the next title update runs kind 0. */
void Title_reset_task_state(u8* rec) {
    rec[0] = 0; /* PS1-layout: task kind */
    rec[1] = 0; /* PS1-layout: task step */
}

extern u8 Game_work[]; /* Game_work, read here by byte offset (PS1-layout); [] keeps lui addressing (outside the gp window) */
extern u16 Pad_state_port1_now[], Pad_state_port1_edge[];
void Title_menu_tabs_draw(s32 tab);
#define GW_U8(o) (gw[o])
#define GW_U16(o) (*(u16 *)(gw + (o)))

/* The title menu object (step = the byte at +1, the cursor = the signed byte at +0xC): steps 0 and 1 wait for the fade and set the hold timer
 * (u16 at +4) to 0x384, step 2 runs the shared updates, step 3 is the menu itself: Up and Down (0x10, 0x40) move the cursor (four entries, the
 * last only when the u16 at Game_work+0x18 is set), Left and Right (0x80, 0x20) at the cursor 3 step the byte at Game_work+0x5B between 0 or 1
 * and 2 (0 is allowed only when the u16 at +0x1A is set), and a confirm press (0x4008) acts on the cursor: 0 goes to step 2 of this object,
 * 1 and 2 switch the object to kinds 5 and 6, 3 steps the byte at +0x5B once more; 0x1000 returns to kind 2 step 1. Step 5 leaves for Game_run_main_task.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already instruction for instruction the asm with the []-declared externs, the form
 * docs/compiler.md ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL for that declaration
 * and its jump table. The table is the object's .rodata (make check byte-identical); the declarations it used from the other NON_MATCHING
 * block and from below were moved up here. */
void Title_menu_step(u8 *obj) {
    u8 *gw = Game_work;
    s32 opt;
    s32 sound;

    switch (((TaskRec *)obj)->b.sub) {
    case 0:
        if (Fade_timer[0] != 0) {
            break;
        }
        Fade_start_task(1);
        obj[1]++; /* PS1-layout */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        *(u16 *)(obj + 4) = 0x384; /* PS1-layout */
        obj[1]++; /* PS1-layout */
        GW_U8(0x50) = 0;
        GW_U8(0x51) = 0;
        Title_draw_backdrop();
        Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
        break;
    case 2:
        Title_draw_backdrop();
        Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
        Title_advance_step_after_fade(obj);
        break;
    case 3:
        Title_draw_backdrop();
        Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
        if ((Pad_state_port1_edge[0] & 0x10) && (s8)obj[0xC] > 0) { /* PS1-layout */
            Sound_queue_command(0x81, 1, 0);
            obj[0xC]--; /* PS1-layout */
            return;
        }
        if (Pad_state_port1_edge[0] & 0x40) {
            /* the cursor as a signed byte: without the (s8) cast, 1 differing line (formlint) */
            s32 cur = (s8)obj[0xC]; /* PS1-layout */

            if (GW_U16(0x18) != 0 ? cur < 3 : cur < 2) {
                Sound_queue_command(0x81, 1, 0);
                obj[0xC]++; /* PS1-layout */
                return;
            }
        }
        if ((Pad_state_port1_edge[0] & 0x80) && (s8)obj[0xC] == 3) { /* PS1-layout */
            Sound_queue_command(0x81, 1, 0);
            GW_U8(0x5B)--;
            /* the byte read back signed: without the (s8) cast, 29 differing lines, size 1028 -> 1024 B (formlint) */
            opt = (s8)GW_U8(0x5B);
            if ((GW_U16(0x1A) == 0 && opt <= 0) || (GW_U16(0x1A) != 0 && opt < 0)) {
                GW_U8(0x5B) = 2;
            }
        }
        if ((Pad_state_port1_edge[0] & 0x20) && (s8)obj[0xC] == 3) { /* PS1-layout */
            Sound_queue_command(0x81, 1, 0);
            GW_U8(0x5B)++;
            if ((s8)GW_U8(0x5B) >= 3) {
                if (GW_U16(0x1A) != 0) {
                    GW_U8(0x5B) = 0;
                } else {
                    GW_U8(0x5B) = 1;
                }
            }
        }
        if (Pad_state_port1_edge[0] & 0x4008) {
            switch ((s8)obj[0xC]) { /* PS1-layout */
            case 0:
                obj[1] += 2; /* PS1-layout */
                Fade_start_task(0x16);
                Sound_queue_command(0xA6, 0, 0);
                break;
            case 1:
                obj[0] = 5; /* PS1-layout */
                obj[1] = 0; /* PS1-layout */
                Fade_start_task(9);
                Sound_queue_command(0xA7, 0, 0);
                break;
            case 2:
                obj[0] = 6; /* PS1-layout */
                obj[1] = 0; /* PS1-layout */
                Fade_start_task(9);
                Sound_queue_command(0xA8, 0, 0);
                break;
            case 3:
                GW_U8(0x5B)++;
                sound = 0x81;
                if ((s8)GW_U8(0x5B) >= 3) {
                    if (GW_U16(0x1A) != 0) {
                        GW_U8(0x5B) = 0;
                    } else {
                        GW_U8(0x5B) = 1;
                        sound = 0x81;
                    }
                }
                Sound_queue_command(sound, 1, 0);
                break;
            }
        } else if (Pad_state_port1_edge[0] & 0x1000) {
            Sound_queue_command(0x83, 1, 0);
            *(u16 *)(obj + 0xE) = 1; /* PS1-layout */
            obj[0] = 2; /* PS1-layout */
            obj[1] = 1; /* PS1-layout */
        }
        break;
    case 5:
        Title_draw_backdrop();
        Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
        Moji_work_stop_all();
        D_800C1B92[0] = 0;
        Thread_request_reopen(Game_run_main_task);
        break;
    }
}
#undef GW_U8
#undef GW_U16

/* The title's Continue object (kind 5; the object is the byte record `task`: kind at +0, step at +1, hold timer u16 at +4, the cursor = the signed
 * byte at +0xC). Step 0 waits for the fade-in countdown Fade_timer (meanwhile it runs Title_draw_backdrop and Title_menu_tabs_draw with the cursor), then
 * starts fade 1 (Fade_start_task) and steps on; step 1 runs Moji_work_stop_all, sets the hold timer to 0x384 and steps on; step 2 clears the pad edge
 * and state words, opens the card screens (Card_screen_step(0), the load screen's state machine), runs the shared update Title_update_scene_frame and steps
 * on once the fade is done (Title_advance_step_after_fade); step 3 steps the card screens until they are done (the step byte moves by what Card_screen_step
 * returns); step 4 calls Fade_start_task(0x16) and leaves for Game_run_main_task when D_800C1B92 is 1, otherwise starts fade 9 and goes back to kind 4
 * step 0. Every call ends in Menu_draw_backdrop. */
s32 Card_screen_step(s32 mode);

void Title_continue_step(u8 *task) {
    switch (((TaskRec *)task)->b.sub) {
    case 0:
        if (Fade_timer[0] != 0) {
            Title_draw_backdrop();
            Title_menu_tabs_draw((s8)task[0xC]); /* PS1-layout */
            break;
        }
        Fade_start_task(1);
        task[1]++; /* PS1-layout: step at +1 */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        *(u16 *)(task + 4) = 0x384; /* PS1-layout */
        task[1]++; /* PS1-layout: step at +1 */
        break;
    case 2:
        Pad_state_port1_edge[0] = 0;
        Pad_state_port1_now[0] = 0;
        Card_screen_step(0);
        Title_update_scene_frame();
        Title_advance_step_after_fade(task);
        break;
    case 3:
        task[1] = task[1] + Card_screen_step(0); /* PS1-layout: step at +1 */
        Title_update_scene_frame();
        break;
    case 4:
        if (D_800C1B92[0] == 1) {
            Fade_start_task(0x16);
            Menu_draw_backdrop();
            Thread_request_reopen(Game_run_main_task);
        } else {
            Fade_start_task(9);
            Title_update_scene_frame();
            task[0] = 4; /* PS1-layout: kind at +0 */
            task[1] = 0; /* PS1-layout: step at +1 */
        }
        break;
    }
    Menu_draw_backdrop();
}

extern s32 D_80098A58[]; /* the debug/option flag word (bit 0x40000000 ends the wait of step 2) */
extern u32 Pad_layout_message[]; /* the text handed to Moji_start_slot_message */

/* The object of a message screen: step 0 waits for the fade Fade_timer to be 0 (the fade step and the cursor of Title_menu_tabs_draw run while it is not), then closes the message windows and starts
 * the text Pad_layout_message in slot 0 (entry -1) with the hold timer (u16 at +4) at 0x384; step 2 ends the screen (step 0, object kind 4) when D_80098A58 bit 0x40000000 or a button bit 8 is set,
 * with the sound 0x83 on the button. The step is the byte at +1. */
void Title_message_step(u8 *task) {
    switch (((TaskRec *)task)->b.sub) {
    case 0:
        if (Fade_timer[0] != 0) {
            Title_draw_backdrop();
            Title_menu_tabs_draw((s8)task[0xC]); /* PS1-layout */
            break;
        }
        Fade_start_task(1);
        task[1]++; /* PS1-layout */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        Moji_start_slot_message(0, Pad_layout_message[0], -1);
        *(u16 *)(task + 4) = 0x384; /* PS1-layout */
        task[1]++; /* PS1-layout */
        Title_update_scene_frame();
        break;
    case 2:
        if ((D_80098A58[0] & 0x40000000) || (Pad_state_port1_edge[0] & 8)) {
            if (Pad_state_port1_edge[0] & 8) {
                Sound_queue_command(0x83, 1, 0);
            }
            Fade_start_task(9);
            task[0] = 4; /* PS1-layout */
            task[1] = 0; /* PS1-layout */
        }
        Title_update_scene_frame();
        break;
    }
    Menu_draw_backdrop();
}

/* When the fade countdown reaches zero, advances the title task's step byte at +1. */
void Title_advance_step_after_fade(u8 *task) {
    if (Fade_timer[0] == 0) {
        task[1]++; /* PS1-layout: task step */
    }
}

/* When the fade countdown reaches zero, advances the title task kind and resets its step. */
void Title_advance_kind_after_fade(u8 *task) {
    if (Fade_timer[0] == 0) {
        task[1] = 0; /* PS1-layout: task step */
        task[0]++; /* PS1-layout: task kind */
    }
}
