#include "common.h"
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

/* One kernel-thread slot (PS1-layout, 0x80 bytes, four at THREAD_SLOTS); D_801F8300 holds the address of the running
 * one. state: 0 free, 1 waiting val frames, 2 and 4 ready to run, 0x7F running. The first two fields are also how
 * func_80012E98 hands a value to the scheduler. */
typedef struct {
    u16 state;      /* 0x00 */
    u16 val;        /* 0x02 */
    u8 pad4[4];
    u32 handle;     /* 0x08, the OpenTh handle */
    u32 tcb;        /* 0x0C, the thread's TCB */
    u32 sp;         /* 0x10 */
    u32 entry;      /* 0x14, the routine address a development loader reads in (func_80012FEC, func_800130D0) */
    u8 pad18[4];
    u32 image;      /* 0x1C, where the loader puts the program */
    u8 pad20[0x24];
    u32 gp;         /* 0x44 */
    u8 pad48[0x28];
    u8 restore;     /* 0x70, set while the VSync callback is stopped */
    u8 pad71[0xF];
} ThreadSlot;
PS1_LAYOUT(ThreadSlot, 0x80);

/* The part of a kernel thread control block the setup touches (psx-spx, "BIOS Threads"; 0xC0 bytes each). */
typedef struct {
    u8 pad0[0x78];
    u32 gp;         /* 0x78 */
    u8 pad7C[0x18];
    u32 sr;         /* 0x94 */
    u8 pad98[0xC0 - 0x98];
} Tcb;
PS1_LAYOUT(Tcb, 0xC0);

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

/* One display buffer (PS1-layout, 0x90 bytes, two of them in a row from 0x800C0C48): the display environment, the
 * drawing environment and an eight-entry ordering table. The symbol the code reaches them by is the DRAWENV of the
 * first, D_800C0C5C, so the base is 0x14 below it. */
typedef struct {
    DISPENV disp;
    DRAWENV draw;
    u32 ot[8];
} GameDB;
PS1_LAYOUT(GameDB, 0x90);
STATIC_ASSERT(sizeof(DISPENV) == 0x14, dispenv_is_draw_offset);

extern u8 D_800C0C5C[]; /* the first GameDB's .draw; extent unknown, incomplete array keeps absolute addressing */

extern u8 D_800C0C00[], D_800C0D68[]; /* two PadState; incomplete arrays keep absolute addressing */
void Pad_double_tap_update(PadState *pad);

void Pad_double_tap_button(PadState *pad, s32 mask, s32 i);

extern s32 D_800979D8;
extern u32 D_801F8300[]; /* one word, the address of a ThreadSlot; incomplete array keeps absolute addressing */
extern s32 D_80097864; /* the debug flag; at gp itself */
extern GameDB D_800C0C48[]; /* the two display buffers */
/* D1 amendment, user 2026-11-11 11:25 Q-F1: scalar display-buffer address,
 * reached absolutely through game.c absolute_externs. */
extern u32 D_80098934; /* the address of the buffer being filled */
extern u8 D_80098A8C;
extern u32 D_80098158; /* a code address (the callback func_80012C80 runs); PS1-layout, stored with PS1_FN_ADDR */
/* vsyncs since the last frame ended: the VSync callback func_800123FC adds 1, the frame loop waits on it and clears it. volatile because an
 * interrupt writes it; reached by lui/%lo: `absolute_externs` in config/compilers.yaml (D1 amendment, user 2026-11-11 small Q1). */
extern volatile s32 Frame_vsync_count;

/* The objects below lie outside the gp window or are read as full addresses by the original; unsized arrays keep that
 * addressing, no layout claim. */
extern s32 D_800D9BCC[], D_800D9BD0[];   /* both set from VSync(1) each frame */
extern volatile s32 D_80098A90; /* the last DrawSync(1) result; volatile only to order its store in func_80011C90 (see the marker there) */
extern s32 D_80098810[];                 /* nonzero: skip DrawOTag */
extern s32 D_80098864[];                 /* the scene number */
extern u32 D_800806EC[];                 /* per-scene word table, rows of 8 bytes, two words each */
extern u32 D_800A4D40[], D_8009BF88[], D_8009AE48[]; /* ordering tables, ClearOTagR'd (two buffers each) */
void __main(void);
void func_80012938(void);
void func_80012E10(s32 idx, void (*fn)(void));
void func_800131FC(void);
void func_80012C80(void);
void func_80017734(void);
void func_8001A110(void);
void Cd_supervise(void);
void func_800203A8(void);
void func_80053B40(void);
void func_80064060(void);
void func_80017B24(void);
void func_800178FC(void);
void Game_system_init(void);
void Pads_update(void);

/* FAKEMATCH(volatile): D_80098A90 is declared volatile only to order its DrawSync(1) store after the move of a0 (it is written only here and never read; refused 2026-11-11 11:25 Q-F3) */
void func_80011C90(void) {
    GameDB *db;
    u32 *row;
    s32 buf;
    u32 lim;
    u8 *vsync_lim;
    u8 *cur_buf;

    __main();
    if (D_80097864 == 0) {
        func_80012938();
    }
    Game_system_init();
    func_80012E10(0, func_800131FC);
    vsync_lim = (u8 *)MEMMAP_PTR(SCRATCHPAD(1));
    cur_buf = (u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    for (;;) {
        PC_HOOK(frame);
        /* wait until `scratchpad[1]` vsyncs have passed since the last frame */
        lim = *vsync_lim;
        do {
            PC_HOOK(idle, Frame_vsync_count < lim);
        } while (Frame_vsync_count < lim);
        Frame_vsync_count = 0;
        D_800D9BCC[0] = D_800D9BD0[0] = VSync(1);
        D_80098A90 = DrawSync(1);
        DrawSync(0);
        ResetGraph(1);
        if (D_80098A8C == 0) {
            PutDispEnv(PS1_P(GameDB, D_80098934));
            PutDrawEnv(&PS1_P(GameDB, D_80098934)->draw);
        }
        func_80017734();
        if (D_80098810[0] == 0) {
            DrawOTag(&PS1_P(GameDB, D_80098934)->ot[7]);
        }
        Pads_update();
        /* flip the buffer: the other display buffer and ordering tables are cleared and become current */
        buf = *cur_buf ^ 1;
        db = &D_800C0C48[buf];
        *cur_buf = buf;
        D_80098934 = PS1_A(db);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)) = PS1_A(D_800A4D40 + ((u32)buf << 12));
        ClearOTagR(db->ot, 8);
        ClearOTagR(D_800A4D40 + (*cur_buf << 12), 0x1000);
        ClearOTagR(D_8009BF88 + (*cur_buf << 9), 0x200);
        ClearOTagR(D_8009AE48 + (*cur_buf << 9), 0x200);
        row = D_800806EC + D_80098864[0] * 2;
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = row[*cur_buf];
        func_80012C80();
        PC_HOOK(cpu_threads);
        func_8001A110();
        Cd_supervise();
        func_800203A8();
        func_80053B40();
        func_80064060();
        DrawSync(0);
        func_80017B24();
        func_800178FC();
        if (D_80097864 != 0) {
            /* Q-F2, user 2026-11-11 11:25: the original debug trap is break 1,0. */
            PS1_BREAK(1, 0);
        }
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) += 1;
    }
}

extern u8 D_800C0FC0[]; /* the third pad-sized block (cleared with the two pad states) */
extern u32 D_800C0C34[], D_800C0D9C[]; /* a pad state's word at +0x34 */
extern s32 D_800D9B00[], D_80098824[], D_80098864[];
extern s16 D_800BAEB0[]; /* the 64-entry cosine and sine tables, filled below */
void Cd_loader_init(void);
void Card_init(void);
void func_80019DE0(void);
void Game_display_setup(void);
void func_80012BC4(void);
s32 func_800123FC(void);
void func_8002037C(void);

/* The program's one-time start-up (Logo_system_init is its twin in the LOGO program): resets callbacks and starts the CD loader, resets the GPU and sets video mode 0 and the GTE offset (0xA0, 0x78) and screen distance 0x180, zeroes the three pad-sized blocks and starts the two pads (InitPAD, StartPAD), sets up the display buffers and the thread slots, installs the VSync callback and fills the 64-entry cosine and sine tables D_800BAEB0 / D_800BBCF8 (angle step 0x40 of 0x1000). */
void Game_system_init(void) {
    s32 angle;

    ResetCallback();
    Cd_loader_init();
    ResetGraph(3);
    D_80098A8C = 1;
    SetVideoMode(0);
    InitGeom();
    SetGeomOffset(0xA0, 0x78);
    SetGeomScreen(0x180);
    func_800177CC(D_800C0C00, D_800C0C00 + 0x4C8);
    func_800177CC(D_800C0D68, D_800C0D68 + 0x4C8);
    func_800177CC(D_800C0FC0, D_800C0FC0 + 0x4C8);
    InitPAD(D_800C0C00, 8, D_800C0D68, 8);
    D_800C0C34[0] = 0x4001;
    D_800C0D9C[0] = 0x4001;
    angle = 0;
    StartPAD();
    Card_init();
    func_80019DE0();
    ChangeClearPAD(0);
    Game_display_setup();
    func_80012BC4();
    D_80098934 = PS1_A(D_800C0C48);
    D_800D9B00[0] = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) = 0;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    VSyncCallback(func_800123FC);
    D_80098824[0] = 0;
    D_80098864[0] = 0;
    do {
        D_800BAEB0[angle >> 6] = rcos(angle);
        D_800BBCF8[angle >> 6] = rsin(angle);
        angle += 0x40;
    } while (angle < 0x1000);
    func_8002037C();
}

void Game_buf_reset(GameDB *db);

/* Sets up the two 320 x 240 display buffers: buffer 0 draws at y 0 and shows y 0x100, buffer 1 the reverse, then resets each (Game_buf_reset). */
void Game_display_setup(void) {
    GameDB *db0;
    GameDB *db1;

    SetDefDrawEnv(D_800C0C5C, 0, 0, 0x140, 0xF0);
    db0 = (GameDB *)(D_800C0C5C - 0x14); /* PS1-layout: D_800C0C5C is db0->draw */
    SetDefDispEnv(db0, 0, 0x100, 0x140, 0xF0);
    SetDefDrawEnv(D_800C0C5C + sizeof(GameDB), 0, 0x100, 0x140, 0xF0); /* PS1-layout: db1->draw */
    db1 = db0 + 1;
    SetDefDispEnv(db1, 0, 0, 0x140, 0xF0);
    Game_buf_reset(db0);
    Game_buf_reset(db1);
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
    Pad_update((PadState *)D_800C0C00);
    Pad_update((PadState *)D_800C0D68);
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

/* The VSync callback: adds 1 to the frame's vsync count and returns it (the reload is the volatile object's). */
s32 func_800123FC(void) {
    Frame_vsync_count += 1;
    return Frame_vsync_count;
}

extern u16 D_800C0C26[], D_800C0D8E[]; /* `now` (+0x26) of the two PadState records at D_800C0C00 and D_800C0D68; [] keeps lui addressing (outside the gp window) */
/* Toggles the debug flag D_80097864 when the current-button halfword of the first pad record, D_800C0C26, has all of 0xF00 set and that of the second, D_800C0D8E,
 * has 0x2000 set (a button combination; which buttons is not read). Where it is called from is not known. */
void func_80012424(void) {
    if ((D_800C0C26[0] & 0xF00) == 0xF00 && (D_800C0D8E[0] & 0x2000) != 0) {
        D_80097864 ^= 1;
    }
}

#ifdef NON_MATCHING
typedef struct {
    u8 x, y, z, pad; /* text position: column (x 8 px), row, and the z field at bit 17 */
    u32 str;         /* PS1 address of the label (C1) */
} CrashRow;
PS1_LAYOUT(CrashRow, 8);
extern CrashRow D_80080730[]; /* the 37 fixed labels of the register page */
extern CrashRow D_80080858[]; /* the title row, then the two break-code messages (0x1C00, 0x1800) */
extern u8 D_800979A4[];       /* "%08x" */
extern u16 D_800C0D92[];      /* pad bits of the second PadState record (D_800C0D68 + 0x2A): bit 0 pages, bit 0x1000 toggles */
extern s8 D_800987D4[];
extern u32 D_80010000[];      /* 16 PS1 addresses of the exception-code names */
void func_80020A40(void);
void func_80012988(u32 *cursor);
void func_80012A5C(u32 addr, u32 mode);

#define CRASH_POS(r) (((u32)(r).x << 3) | ((u32)(r).y << 12) | ((u32)(r).z << 17))

/* The crash screen, handler of event 0xF0000010: copies the 16 exception-code names and the faulting thread's 48 TCB words, resets
 * both display buffers, then loops forever drawing the register page (cause, EPC, registers) or, on pages 1-3, a memory dump; pad bit 0 turns the
 * page, bit 0x1000 switches the dump between RAM and scratchpad. FUNCTIONAL (test src/pc/functest/func_8001246C.c); PC_HOOK(frame)
 * at the loop top is the PC build's bounded exit (empty on PS1); the TCB and frame buffers are reached as PS1 addresses (C1). */
s32 func_8001246C(void) {
    u32 names[16];
    u32 cursors[2];
    u32 regs[48];
    u32 *tcb;
    u32 cause, epc, code, toggle, page, buf, pad, hi, col;
    s32 i;
    CrashRow *t;
    u8 *cur_buf;

    for (i = 0; i < 16; i++) {
        names[i] = D_80010000[i];
    }
    tcb = PS1_P(u32, *PS1_P(u32, *(u32 *)MEMMAP_PTR(PS1_KSEG0_BASE + PS1_KVAR_PCB)));
    for (i = 0; i < 48; i++) {
        regs[i] = tcb[i];
    }
    cause = tcb[0x98 / 4];
    epc = tcb[0x88 / 4];
    ExitCriticalSection();
    toggle = 0;
    cursors[0] = PS1_KSEG0_BASE;
    cursors[1] = PS1_SCRATCH_BASE;
    D_800C0C48[0].draw.ofs[1] = 0;
    D_800C0C48[0].draw.clip.y = 0;
    D_800C0C48[0].disp.disp.y = 0x100;
    D_800C0C48[0].draw.isbg = 1;
    D_800C0C48[0].draw.dtd = 0;
    D_800C0C48[0].draw.dfe = 1;
    D_800C0C48[1].draw.ofs[1] = 0x100;
    D_800C0C48[1].draw.clip.y = 0x100;
    D_800C0C48[1].disp.disp.y = 0;
    D_800C0C48[1].draw.isbg = 1;
    D_800C0C48[1].draw.dtd = 0;
    D_800C0C48[1].draw.dfe = 1;
    D_80098824[0] = 0;
    func_80020A40();
    page = 0;
    t = D_80080858;
    code = (cause >> 2) & 0xF;
    cur_buf = (u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    for (;;) {
        PC_HOOK(frame);
        VSync(0);
        PutDispEnv(&PS1_P(GameDB, D_80098934)->disp); /* the asm reloads D_80098934 for each call */
        PutDrawEnv(&PS1_P(GameDB, D_80098934)->draw);
        DrawOTag(&PS1_P(GameDB, D_80098934)->ot[7]);
        Pads_update();
        buf = *cur_buf ^ 1;
        D_80098934 = PS1_A(&D_800C0C48[buf]);
        *cur_buf = buf;
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x3C)) = PS1_A(D_800A4D40 + (buf << 12));
        ClearOTagR(D_800C0C48[buf].ot, 8);
        ClearOTagR(D_800A4D40 + ((u32)*cur_buf << 12), 0x1000);
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = CRASH_PRIM_BUF + ((u32)*cur_buf << 17);
        func_800203A8();
        D_800987D4[0] = 0;
        func_8001FE38(CRASH_POS(t[0]), PS1_P(u8, t[0].str), names[code]);
        pad = D_800C0D92[0];
        if (pad & 1) {
            page = (page + 1) & 3;
        }
        if (pad & 0x1000) {
            toggle ^= 1;
        }
        if (page != 0) {
            func_80012988(&cursors[toggle]);
            func_80012A5C(cursors[toggle], page - 1);
            continue;
        }
        if (code == 9) { /* break: the code field of the instruction at epc */
            hi = *PS1_P(u32, epc) >> 6;
            if (hi == 0x1800) {
                func_8001FE38(CRASH_POS(t[2]), PS1_P(u8, t[2].str));
            } else if (hi == 0x1C00) {
                func_8001FE38(CRASH_POS(t[1]), PS1_P(u8, t[1].str));
            } else {
                func_8001FE38(0x3010, D_800979A4, hi);
            }
        }
        func_8001FE38(0x20B0, D_800979A4, epc);
        for (i = 0; i < 37; i++) {
            func_8001FE38(CRASH_POS(D_80080730[i]), PS1_P(u8, D_80080730[i].str));
        }
        col = 0;
        for (i = 0; i < 32; i++) { /* r0..r31: 20 rows in the first column, the rest in the second */
            if (i >= 20) {
                col = 1;
            }
            func_8001FE38(((col * 20 + 7) << 3) | ((i - col * 20 + 4) << 12), D_800979A4, regs[2 + i]);
        }
        for (i = 0; i < 5; i++) { /* epc, hi, lo, sr, cause */
            func_8001FE38(0x100D8 + i * 0x1000, D_800979A4, regs[0x22 + i]);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_8001246C);
#endif

extern s32 D_800988D8;
s32 func_8001246C(void);

/* Opens the event 0xF0000010 (spec 0x1000, mode 0x1000, handler func_8001246C) in a critical section, keeps its handle in D_800988D8
 * and enables it. func_80011C90 calls it once when D_80097864 is 0. */
void func_80012938(void) {
    EnterCriticalSection();
    D_800988D8 = OpenEvent(0xF0000010, 0x1000, 0x1000, func_8001246C);
    EnableEvent(D_800988D8);
    ExitCriticalSection();
}

/* Memory-viewer cursor: subtracts (mask 0x10) or adds (mask 0x40) 8 * step to the address *cursor, where the second pad's mask
 * 0x8000/0x4000/0x2000 picks step 0x10/0x100/0x1000 (else 1). The new address is kept only if it stays inside RAM (KSEG0 up to
 * PS1_KSEG0_CURSOR_LIMIT) or the scratchpad (up to PS1_SCRATCH_CURSOR_LIMIT), the region it started in; else *cursor is restored. */
void func_80012988(u32 *cursor) {
    u32 saved = *cursor;
    u32 step = 1;
    if (D_800C0D8E[0] & 0x8000) { step = 0x10; }
    if (D_800C0D8E[0] & 0x4000) { step = 0x100; }
    if (D_800C0D8E[0] & 0x2000) { step = 0x1000; }
    if (D_800C0D8E[0] & 0x10) { *cursor = saved - (step << 3); }
    if (D_800C0D8E[0] & 0x40) { *cursor += step << 3; }
    if (saved >= PS1_KSEG0_BASE) {
        if (*cursor >= PS1_KSEG0_BASE) { if (*cursor <= PS1_KSEG0_CURSOR_LIMIT) { return; } }
    } else {
        if (*cursor >= PS1_SCRATCH_BASE) { if (*cursor <= PS1_SCRATCH_CURSOR_LIMIT) { return; } }
    }
    *cursor = saved;
}

INCLUDE_RODATA("asm/us/main/nonmatchings/game", D_80010000);

#ifdef NON_MATCHING
extern s8 D_800987D4[]; /* unsized, as in game_800485E4.c and game_8006259C.c */
extern u8 D_800979AC[]; /* unsized: its address is an argument (the word-row format) */
extern u8 D_800979BC[]; /* the halfword-row format */

/* Memory-viewer dump: clears D_800987D4, then prints 16 rows of 8 bytes from the PS1 address addr at positions 0x5010, 0x6010, ...
 * (one text line per row): mode 0 as two words (D_800979AC), mode 1 as four halfwords (D_800979BC), mode 2 as eight bytes; any
 * other mode prints nothing. Only func_8001246C (the 0xF0000010 event handler, FUNCTIONAL) calls it.
 * FUNCTIONAL; equivalence test: src/pc/functest/func_80012A5C.c. The address stays a u32 (C1), each row read through PS1_P.
 * This body builds the original's code exactly except the byte format's address: as a literal its .rodata lands ahead of
 * the D_80010000 blob (func_8001246C's name-table initializer, still asm), so it stays FUNCTIONAL (docs/hard-m7-retry32a.md). */
void func_80012A5C(u32 addr, u32 mode) {
    u32 i;

    D_800987D4[0] = 0;
    switch (mode) {
    case 0:
        for (i = 0; i < 16; i++) {
            u32 *w = PS1_P(u32, addr + i * 8);
            func_8001FE38((0x5000 + i * 0x1000) | 0x10, D_800979AC, addr + i * 8, w[0], w[1]);
        }
        break;
    case 1:
        for (i = 0; i < 16; i++) {
            u16 *h = PS1_P(u16, addr + i * 8);
            func_8001FE38((0x5000 + i * 0x1000) | 0x10, D_800979BC, addr + i * 8, h[0], h[1], h[2], h[3]);
        }
        break;
    case 2:
        for (i = 0; i < 16; i++) {
            u8 *b = PS1_P(u8, addr + i * 8);
            /* PS1-layout: the row's bytes 0..7 */
            func_8001FE38((0x5000 + i * 0x1000) | 0x10, (const u8 *)"%08x %02x %02x %02x %02x %02x %02x %02x %02x", addr + i * 8, b[0],
                          b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012A5C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80012BC4.c (pc_functest: the four slots' fields, the TCBs' status words, the nine routine words and the running-slot word, every other byte kept, TCB table in KSEG0 or KSEG1 form). */
extern u32 D_80080870[]; /* the nine thread routine words (code addresses), copied verbatim into THREAD_ROUTINES */

/* Initialise the four thread slots (state free, sp from the stack area, gp from the BIOS thread block, the TCB of each
 * slot with the status register set), copy the routine table and make slot 0 the running one. */
void func_80012BC4(void) {
    ThreadSlot *slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS);
    u32 *dst;
    s32 i;
    u32 stack = THREAD_STACKS;
    u32 off = sizeof(Tcb);
    /* The kernel variable at 0x110 holds the base of the TCB table; the game reads it as `lw 0x110($zero)` (KUSEG), as PS1_KUSEG_P
     * does on the PS1 (the KSEG0 alias of the same word on the PC). Entry 0's gp is every slot's gp. m7-retry41mfix: 22 differing
     * lines (diff.py --nonmatching), 188 / 188 B, score 995 (was 27, 192 B); left: the asm's 0x100 base register for the loop's read. */
    u32 tcbs = *PS1_KUSEG_P(u32, PS1_KVAR_TCB);
    u32 gp = PS1_P(Tcb, tcbs)->gp;

    for (i = 0; i < 4; i++) {
        slot->state = 0;
        slot->tcb = *PS1_KUSEG_P(u32, PS1_KVAR_TCB) + off; /* before sp/gp: the order the asm's register use needs (an order device, refused for MATCHING 11-04/11-09) */
        slot->sp = stack;
        stack += 0x400;
        slot->gp = gp;
        off += sizeof(Tcb);
        PS1_P(Tcb, slot->tcb)->sr = 0x40000404;
        slot->restore = 0;
        slot++;
    }
    dst = (u32 *)MEMMAP_PTR(THREAD_ROUTINES);
    for (i = 0; i < 9; i++) {
        *dst++ = D_80080870[i];
    }
    D_801F8300[0] = THREAD_SLOTS;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80012BC4);
#endif

s32 func_800123FC(void);
typedef void ThreadFn(void);

#define CURRENT_SLOT_WORD (*(u32 *)MEMMAP_PTR(THREAD_CURRENT))
#define SLOT_NOW() PS1_P(ThreadSlot, CURRENT_SLOT_WORD)

/* One pass over the four thread slots: run each one that is ready (state 2, 4 or 0x7F) or whose wait is over
 * (state 1 counts val down). After a slot ran, a pending restore re-installs the VSync callback, and a pending
 * reopen request (D_800979D8, from func_80012F78) closes the slot's thread and opens it again on D_80098158.
 * The running-slot word is reached through its address (CURRENT_SLOT_WORD) at every use but the first two (other forms: 28 differing lines). */
void func_80012C80(void) {
    D_801F8300[0] = THREAD_SLOTS;
    do {
        {
            ThreadSlot *slot = PS1_P(ThreadSlot, D_801F8300[0]);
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
            VSyncCallback(func_800123FC);
            SLOT_NOW()->restore = 0;
        }
        if (D_800979D8 != 0) {
            D_800979D8 = 0;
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

/* Open the thread of slot idx on routine fn (a critical section around the kernel call) and mark the slot ready.
 * MATCHING (m7-farmperm3, a farm permuter best of score 30): the slot address is computed again at each of the four uses (a local holding it is 13 differing lines). */
#define SLOT_AT(i) ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + (i))
void func_80012E10(s32 idx, void (*fn)(void)) {
    EnterCriticalSection();
    SLOT_AT(idx)->handle = OpenTh(fn, SLOT_AT(idx)->sp, SLOT_AT(idx)->gp);
    ExitCriticalSection();
    SLOT_AT(idx)->state = 2;
}
#undef SLOT_AT

/* Hands `val` to the thread scheduler through the running thread's slot (val and state 1) and switches to the main thread. */
void func_80012E98(s16 val) {
    ThreadSlot *msg = PS1_P(ThreadSlot, D_801F8300[0]);

    msg->val = val;
    msg->state = 1;
    ChangeTh(TH_HANDLE(0));
}

/* Ends the running thread: frees its slot, closes its thread (critical section around the kernel call) and switches to the main thread. */
void func_80012ECC(void) {
    u32 *curp = (u32 *)MEMMAP_PTR(THREAD_CURRENT);

    PS1_P(ThreadSlot, *curp)->state = 0;
    EnterCriticalSection();
    CloseTh(PS1_P(ThreadSlot, *curp)->handle);
    ExitCriticalSection();
    ChangeTh(TH_HANDLE(0));
}

/* Frees thread slot `idx` (state 0) and closes its thread (critical section around the kernel call). */
void func_80012F24(s32 idx) {
    ThreadSlot *slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + idx;

    slot->state = 0;
    EnterCriticalSection();
    CloseTh(slot->handle);
    ExitCriticalSection();
}

/* Asks the thread scheduler to reopen the running thread on `fn` (D_80098158 = fn, reopen request D_800979D8 = 1; func_80012C80 acts on it) and switches to the main thread. */
void func_80012F78(void (*fn)(void)) {
    D_80098158 = PS1_FN_ADDR(fn); /* a code address: the R4 table's PS1 address of the native function (PS1: the address itself) */
    D_800979D8 = 1;
    ChangeTh(TH_HANDLE(0));
}

/* Sets bit 0x40 of the state halfword of thread slot `slot` (the meaning of the bit is not known; func_80012FC8 clears it). */
void func_80012FA4(s32 slot) {
    ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[slot].state |= 0x40;
}

/* Clears bit 0x40 of the state halfword of thread slot `slot` (the undo of func_80012FA4). */
void func_80012FC8(s32 slot) {
    ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS))[slot].state &= 0xFFBF;
}

typedef void LoadedFn(void);

/* The development loader for slot `idx`: reads the program file `name` into that slot: the fields from +0x14 (the entry, 0x3C bytes), the first 0x7B4 bytes of the image, then the rest in 0x800-byte blocks,
 * and starts it in the slot (func_80012E10). The sibling of func_800130D0, which loads into the running thread's slot. */
void func_80012FEC(s32 idx, char *name) {
    u8 header[0x10];
    s32 fd;
    ThreadSlot *slot;
    u8 *dst;

    fd = PCopen(name, 0, 0);
    PCread(fd, header, 0x10);
    slot = (ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + idx;
    PCread(fd, PS1_P(u8, THREAD_SLOTS) + idx * 0x80 + 0x14, 0x3C); /* PS1-layout: the read spans the fields from +0x14 (as func_800130D0; &slot->entry gives a 232-byte version) */
    PCread(fd, PS1_P(void, slot->image), 0x7B4);
    dst = PS1_P(u8, slot->image); /* read again, not cached in a local with the first read's pointer: the plain form (one local for both) is 220 B against 228, 5 lines differing */
    while (PCread(fd, dst, 0x800) == 0x800) {
        dst += 0x800;
    }
    PCclose(fd);
    FlushCache();
    func_80012E10(idx, PS1_FN(LoadedFn, ((ThreadSlot *)MEMMAP_PTR(THREAD_SLOTS) + idx)->entry));
}

/* Development loader: opens the file `name` over the PC link, skips a 16-byte header, reads 0x3C bytes into the running thread's slot (the one THREAD_CURRENT names) from +0x14,
 * then the program (0x7B4 bytes, then 0x800-byte blocks, each read at the slot's load address +0), flushes the code cache and reopens the thread on the routine word read into +0x14
 * (func_80012F78). func_80012FEC is the same for slot `idx`. */
void func_800130D0(char *name) {
    u8 header[0x10];
    s32 fd;
    u32 *curp;
    u8 *dst;

    fd = PCopen(name, 0, 0);
    PCread(fd, header, 0x10);
    curp = (u32 *)MEMMAP_PTR(THREAD_CURRENT);
    PCread(fd, PS1_P(u8, *curp) + 0x14, 0x3C); /* PS1-layout: the read spans the fields from +0x14 */
    PCread(fd, PS1_P(void, PS1_P(ThreadSlot, *curp)->image), 0x7B4);
    dst = PS1_P(u8, PS1_P(ThreadSlot, *curp)->image);
    while (PCread(fd, dst, 0x800) == 0x800) {
        dst += 0x800;
    }
    PCclose(fd);
    FlushCache();
    func_80012F78(PS1_FN(LoadedFn, PS1_P(ThreadSlot, D_801F8300[0])->entry));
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

/* Clears eight halfwords from +0x60 and sixteen bytes from +0x71 of the thread slot whose address D_801F8300 holds (the running thread's). Which fields
 * they are is not known. */
void func_8001319C(void) {
    u32 *p, *q;
    s32 i;

    for (i = 0, p = (u32 *)MEMMAP_PTR(THREAD_CURRENT); i < 8; i++) {
        PS1_P(ThreadSlotClear, *p)->hw[i] = 0;
    }
    for (i = 0, q = (u32 *)MEMMAP_PTR(THREAD_CURRENT); i < 16; i++) {
        PS1_P(ThreadSlotClear, *q)->bytes[i] = 0;
    }
}

/* The body of task 0, installed by func_80011C90 before its frame loop: clears the two-byte record
 * D_80098B1C (TaskStateRec, include/taskrec.h: state +0, sub-step +1), then each frame calls the handler
 * that the state byte selects from D_80080894 (func_8001326C, func_800133D8 (title), func_80013418),
 * passing it the record, and yields (func_80012E98(1)). It never returns; the handlers step `state` and `sub` themselves. */
typedef void TaskStateFn(TaskStateRec *rec);
extern TaskStateRec D_80098B1C[1]; /* addressed by lui/%lo, not $gp: `absolute_externs` in config/compilers.yaml (D1) */
extern u32 D_80080894[]; /* per state: PS1 code address of its handler */

void func_800131FC(void) {
    D_80098B1C[0].state = 0;
    D_80098B1C[0].sub = 0;
    for (;;) {
        PS1_FN(TaskStateFn, D_80080894[D_80098B1C[0].state])(D_80098B1C);
        func_80012E98(1);
    }
}
/* MATCHING (m7-swfix19; was FUNCTIONAL): the length byte is stored through the indexed element before `t` takes its address (reduced by hand
 * from a 15-min farm permuter hit). The old note had the bias the wrong way round: it is our pointer form that cc1 biases by 0xE, not the original's. */
extern DR_MODE D_80098A10[]; /* two draw-mode packets, then the two TILEs below (incomplete arrays keep absolute addressing) */
extern TILE D_80098A28[];
extern s32 D_800C1B20[], D_800C1B24[];
extern u16 D_800C1B28[];
extern s16 D_800C1B2A[], D_800C1B80[], D_800C1B82[], D_800C1B84[], D_800C1B86[];
extern u8 D_800C1B65[], D_800C1B68[], D_800C1B69[];
extern s8 D_800C1B6B[]; /* Game_work's mode byte (signed, as in the other main files) */
void Moji_work_reset(void);
void func_800665E8(void);
void Cd_enqueue_6(s32 file);

/* The first stage's task entry: build the two full-screen black TILE packets (and the draw-mode packets before them),
 * clear the stage state, queue the first CD request and step the task record's state byte. */
void func_8001326C(TaskStateRec *rec) {
    u32 i;

    SetDispMask(1);
    for (i = 0; i < 2; i++) {
        TILE *t;

        setlen(&D_80098A28[i], 3); /* codegen: through t (as the stores below): cc1 walks a pointer biased to t->h, 28 differing lines, 360 vs 364 B */
        t = &D_80098A28[i];
        setcode(t, 0x62);
        t->w = 0x140;
        t->x0 = 0;
        t->y0 = 0;
        t->h = 0xF0;
        SetDrawMode(&D_80098A10[i], 0, 0, GetTPage(2, 2, 0, 0), 0);
    }
    func_80063EF0();
    Moji_work_reset();
    func_800665E8();
    Cd_enqueue_6(0x1D);
    D_800C1B6B[0] = 1;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    D_800C1B20[0] = 0;
    D_800C1B24[0] = 0;
    D_800C1B28[0] = 0;
    D_800C1B2A[0] = 0;
    D_800C1B64[0] = 0;
    D_800C1B65[0] = 0;
    D_800C1B68[0] = 0;
    D_800C1B69[0] = 0;
    D_800C1B80[0] = -1;
    D_800C1B82[0] = -1;
    D_800C1B84[0] = -1;
    D_800C1B86[0] = -1;
    rec->state++;
}

/* D_80098AA8 is the TaskRec of include/taskrec.h (one 12-byte record) */
extern s32 D_80098AAC, D_80098AB0; /* the record's other two words */
void func_80013420(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. */
/* m7-mainfix1: 9 differing lines, 52/64 B; independent assembly model
 * and mutant checks in src/pc/functest/main_task_controls.c. */
/* Matching needs the D1 file-boundary decision for the Z tail after the cut window (docs/hard.md, func_800133D8). */
/* Clears the three record words D_80098AA8, D_80098AAC and D_80098AB0, then restarts the main task at func_80013420 (func_80012F78). The argument is not read. */
void func_800133D8(TaskStateRec *unused) {
    *(s32 *)&D_80098AA8 = 0; /* PS1-layout: the record's first word */
    D_80098AAC = 0;
    D_80098AB0 = 0;
    func_80012F78(func_80013420);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800133D8);
#endif

/* Does nothing; the argument is not used. */
void func_80013418(TaskStateRec *unused) {
}

extern s8 Game_stage[], D_800C1B61[], D_800C1B62[], D_800C1B63[], D_800C1B92[];
void func_800155A4(void);

extern u32 D_80080950[];     /* per state: PS1 code address of its handler */
extern s32 D_80098AB4[];     /* incomplete arrays: the original addresses these two absolutely (lui), as scalars this -G32 file goes gp-relative */
extern s16 D_80098A70[];
extern s16 D_80098A72[]; /* the fade-in countdown the title states wait on (also below) */
/* beyond the gp window: scalars would be gp-relative and fail to link, so these stay incomplete arrays (linking only, not a layout claim) */
extern u16 D_800C0C2A[];
void func_8005C258(void);
void func_8001D888(s32 arg0);
void func_80019FB4(void);
void func_80063BA8(void);
void func_80017994(void);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_80031AA4(void);

typedef void TaskFn(u8 *r);

/* The title screen's task (func_800133D8, state 1 of func_800131FC's table, installs it; the exits of several screens in main, st01, st07
 * and st15 start it again through func_80012F78): sets the scratchpad byte 1 to 2, clears D_80098AB4 and three Game_work bytes, queues CD request 0x14 and runs the screen's set-up
 * calls, then each frame runs the handler of the title object's kind (obj->b.state, table D_80080950: kind 4 is Title_menu_step) and
 * yields. In kind 2 a confirm press (pad bits 0x4008) plays sound 0x82 and switches to the menu (kind 4), at step 1 when the fade-in
 * countdown D_80098A72 is positive or the countdown and the fade overlay flag D_80098A70 are both 0, else at step 0.
 * MATCHING (m7-swfix20; was FUNCTIONAL): the C unchanged but for D_80098AB4 and D_80098A70 as incomplete arrays (8 differing lines as
 * scalars, the two gp-relative accesses; every main file declares D_80098A70 so since m7-swfix21) and TaskRec moved out
 * of func_800133D8's NON_MATCHING block. */
void func_80013420(void) {
    TaskRec *obj = &D_80098AA8;

    *(u8 *)MEMMAP_PTR(SCRATCHPAD(1)) = 2;
    D_80098AB4[0] = 0;
    D_800C1B62[0] = 0;
    D_800C1B63[0] = 0;
    D_800C1B92[0] = 0;
    func_8005C258();
    Cd_enqueue_6(0x14);
    func_8001D888(1);
    func_80019FB4();
    Moji_work_stop_all();
    func_80063BA8();
    func_80063EF0();
    func_80017994();
    for (;;) {
        if (obj->b.state == 2 && (D_800C0C2A[0] & 0x4008)) {
            func_8001A008(0x82, 1, 0);
            if (D_80098A72[0] > 0 || (D_80098A72[0] == 0 && D_80098A70[0] == 0)) {
                obj->b.sub = 1;
            } else {
                obj->b.sub = 0;
            }
            obj->b.state = 4;
        }
        PS1_FN(TaskFn, D_80080950[obj->b.state])((u8 *)obj);
        func_80031AA4();
        func_80012E98(1);
    }
}

/* Title task kind 0 toggles byte 3 and selects stage 1 or 7. It clears the
 * stage sub-index, sets the transition byte to -0x80 and restarts the main task.
 * Title_toggle_stage remains proposed because its PC fixture is outside this pool. */
/* Keep the sub-index clear in each complete stage-selection arm (11-02 ruling).
 * Sharing it after the branch gives 10 differing lines; this form is 100 B. */
void func_80013578(u8 *task) {
    task[3] ^= 1; /* PS1-layout */
    if (task[3] != 0) { /* PS1-layout */
        Game_stage[0] = STAGE_TITLE;
        D_800C1B61[0] = 0;
    } else {
        Game_stage[0] = STAGE_ATTRACT_DEMO;
        D_800C1B61[0] = 0;
    }
    D_800C1B92[0] = -0x80;
    func_80012F78(func_800155A4);
}

extern s32 D_80098810[]; /* nonzero: skip DrawOTag */
extern s32 D_80098864[]; /* the scene number */
extern u8 D_800808A4[], D_800808A8[], D_800808D0[]; /* the first scene's data tables (extents unknown) */
void func_8002E7A8(s32 arg0);
void func_8003697C(void);
void func_8002CFA4(void);
void func_800371A0(u8 *a, u8 *b);
void func_80015428(u8 *arg0);

/* The scene start object: step 0 (once D_80098A72 is 0) resets the actor pools and the scratchpad state and installs the scene's tables,
 * step 1 starts the scene (kind 2). The step is the byte at +1.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void func_800135DC(u8 *obj) {
    /* the step is read as a signed byte: without the (s8) cast, 1 differing line (formlint) */
    switch ((s8)obj[1]) { /* PS1-layout */
    case 0:
        if (D_80098A72[0] == 0) {
            D_80098810[0] = 1;
            D_80098864[0] = 0;
            func_8002E7A8(1);
            func_8003697C();
            func_8002CFA4();
            func_800371A0(D_800808D0, D_800808A8);
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_800808A4);
            obj[1]++; /* PS1-layout */
        }
        break;
    case 1:
        D_80098810[0] = 0;
        *(s16 *)(obj + 0xA) = 0; /* PS1-layout */
        func_80015428(obj);
        func_80017C30(2);
        obj[0] = 2; /* PS1-layout */
        obj[1] = 1; /* PS1-layout */
        break;
    }
}

void Title_draw_backdrop(void);
void func_80014394(void);
void func_80013F8C(u8 *arg0);
void func_80013F60(u8 *arg0);

/* The scene's fade-in/hold/fade-out object: step 0 waits for D_80098A72 to be 0, steps 1, 2 and 4 run the shared updates, step 3 counts
 * the hold timer (u16 at +4, 0x384 frames) down and moves on. The step is the byte at +1.
 * MATCHING (m7-farmperm3: the farm permuter's base score was 0, and the object's jump table is placed as the original's; make check proves the rodata). */
void func_800136B8(u8 *obj) {
    u32 timer;

    switch ((s8)obj[1]) { /* PS1-layout */
    case 0:
        if (D_80098A72[0] != 0) {
            break;
        }
        func_80017C30(2);
        obj[1]++; /* PS1-layout */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        *(u16 *)(obj + 4) = 0x384; /* PS1-layout */
        obj[1]++; /* PS1-layout */
        Title_draw_backdrop();
        break;
    case 2:
        Title_draw_backdrop();
        func_80013F60(obj);
        break;
    case 3:
        Title_draw_backdrop();
        func_80014394();
        timer = *(u16 *)(obj + 4) - 1; /* PS1-layout */
        *(u16 *)(obj + 4) = timer; /* PS1-layout */
        if ((timer << 16) == 0) {
            obj[1]++; /* PS1-layout */
            func_80017C30(10);
        }
        break;
    case 4:
        Moji_work_stop_all();
        Title_draw_backdrop();
        func_80013F8C(obj);
        break;
    }
}

extern u8 D_800979DC[], D_800979EC[]; /* the two blocks func_80038370 takes (extents unknown) */
extern u32 D_800A4D40[]; /* the big ordering tables, 0x1000 words each (two buffers) */
void func_800175D8(void);
void func_800175FC(void);
void func_80016FD4(void);
void func_80038370(s32 *eye, s32 *target);
void func_80028DE0(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Register allocation only (the ordering-table address math is scheduled differently). */
/* Per-frame set-up of the title scene: runs the shared update calls, then links the big ordering table of the current buffer (the one
 * the scratchpad byte 0 selects) behind slot 4 of the buffer's small table, so the small table's chain continues through it. */
void func_800137D4(void) {
    GameDB *db;
    u8 *ot;

    func_800175D8();
    func_80015428((u8 *)&D_80098AA8); /* the TaskRec above */
    func_80016FD4();
    func_80038370((s32 *)D_800979DC, (s32 *)D_800979EC); /* PS1-layout: two 3-word vectors */
    func_800175FC();
    func_80028DE0();
    ot = (u8 *)D_800A4D40 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 14); /* PS1-layout: 0x4000 bytes per buffer */
    db = PS1_P(GameDB, D_80098934);
    /* PS1-layout: each buffer has 4096 ordering-table words. */
    addPrims(&db->ot[4], &((u32 (*)[0x1000])D_800A4D40)[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))][0xFFF], ot);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game", func_800137D4);
#endif

/* Clears the first two bytes (kind and step) of an object record. */
void func_80013890(u8* rec) {
    rec[0] = 0;
    rec[1] = 0;
}

extern u8 D_800C1B10[]; /* Game_work, read here by byte offset (PS1-layout); [] keeps lui addressing (outside the gp window) */
extern u16 D_800C0C26[], D_800C0C2A[];
void Title_menu_tabs_draw(s32 tab);
#define GW_U8(o) (gw[o])
#define GW_U16(o) (*(u16 *)(gw + (o)))

/* The title menu object (step = the byte at +1, the cursor = the signed byte at +0xC): steps 0 and 1 wait for the fade and set the hold timer
 * (u16 at +4) to 0x384, step 2 runs the shared updates, step 3 is the menu itself: Up and Down (0x10, 0x40) move the cursor (four entries, the
 * last only when the u16 at Game_work+0x18 is set), Left and Right (0x80, 0x20) at the cursor 3 step the byte at Game_work+0x5B between 0 or 1
 * and 2 (0 is allowed only when the u16 at +0x1A is set), and a confirm press (0x4008) acts on the cursor: 0 goes to step 2 of this object,
 * 1 and 2 switch the object to kinds 5 and 6, 3 steps the byte at +0x5B once more; 0x1000 returns to kind 2 step 1. Step 5 leaves for func_800155A4.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already instruction for instruction the asm with the []-declared externs, the form
 * docs/compiler.md ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL for that declaration
 * and its jump table. The table is the object's .rodata (make check byte-identical); the declarations it used from the other NON_MATCHING
 * block and from below were moved up here. */
void Title_menu_step(u8 *obj) {
    u8 *gw = D_800C1B10;
    s32 opt;
    s32 sound;

    switch ((s8)obj[1]) { /* PS1-layout */
    case 0:
        if (D_80098A72[0] != 0) {
            break;
        }
        func_80017C30(1);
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
        func_80013F60(obj);
        break;
    case 3:
        Title_draw_backdrop();
        Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
        if ((D_800C0C2A[0] & 0x10) && (s8)obj[0xC] > 0) { /* PS1-layout */
            func_8001A008(0x81, 1, 0);
            obj[0xC]--; /* PS1-layout */
            return;
        }
        if (D_800C0C2A[0] & 0x40) {
            /* the cursor as a signed byte: without the (s8) cast, 1 differing line (formlint) */
            s32 cur = (s8)obj[0xC]; /* PS1-layout */

            if (GW_U16(0x18) != 0 ? cur < 3 : cur < 2) {
                func_8001A008(0x81, 1, 0);
                obj[0xC]++; /* PS1-layout */
                return;
            }
        }
        if ((D_800C0C2A[0] & 0x80) && (s8)obj[0xC] == 3) { /* PS1-layout */
            func_8001A008(0x81, 1, 0);
            GW_U8(0x5B)--;
            /* the byte read back signed: without the (s8) cast, 29 differing lines, size 1028 -> 1024 B (formlint) */
            opt = (s8)GW_U8(0x5B);
            if ((GW_U16(0x1A) == 0 && opt <= 0) || (GW_U16(0x1A) != 0 && opt < 0)) {
                GW_U8(0x5B) = 2;
            }
        }
        if ((D_800C0C2A[0] & 0x20) && (s8)obj[0xC] == 3) { /* PS1-layout */
            func_8001A008(0x81, 1, 0);
            GW_U8(0x5B)++;
            if ((s8)GW_U8(0x5B) >= 3) {
                if (GW_U16(0x1A) != 0) {
                    GW_U8(0x5B) = 0;
                } else {
                    GW_U8(0x5B) = 1;
                }
            }
        }
        if (D_800C0C2A[0] & 0x4008) {
            switch ((s8)obj[0xC]) { /* PS1-layout */
            case 0:
                obj[1] += 2; /* PS1-layout */
                func_80017C30(0x16);
                func_8001A008(0xA6, 0, 0);
                break;
            case 1:
                obj[0] = 5; /* PS1-layout */
                obj[1] = 0; /* PS1-layout */
                func_80017C30(9);
                func_8001A008(0xA7, 0, 0);
                break;
            case 2:
                obj[0] = 6; /* PS1-layout */
                obj[1] = 0; /* PS1-layout */
                func_80017C30(9);
                func_8001A008(0xA8, 0, 0);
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
                func_8001A008(sound, 1, 0);
                break;
            }
        } else if (D_800C0C2A[0] & 0x1000) {
            func_8001A008(0x83, 1, 0);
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
        func_80012F78(func_800155A4);
        break;
    }
}
#undef GW_U8
#undef GW_U16

/* The title's Continue object (kind 5; the object is the byte record `obj`: kind at +0, step at +1, hold timer u16 at +4, the cursor = the signed
 * byte at +0xC). Step 0 waits for the fade-in countdown D_80098A72 (meanwhile it runs Title_draw_backdrop and Title_menu_tabs_draw with the cursor), then
 * starts fade 1 (func_80017C30) and steps on; step 1 runs Moji_work_stop_all, sets the hold timer to 0x384 and steps on; step 2 clears the pad edge
 * and state words, opens the card screens (func_800665FC(0), the load screen's state machine), runs the shared update func_800137D4 and steps
 * on once the fade is done (func_80013F60); step 3 steps the card screens until they are done (the step byte moves by what func_800665FC
 * returns); step 4 calls func_80017C30(0x16) and leaves for func_800155A4 when D_800C1B92 is 1, otherwise starts fade 9 and goes back to kind 4
 * step 0. Every call ends in func_80062368. */
s32 func_800665FC(s32 arg0);

void func_80013CA0(u8 *obj) {
    switch ((s8)obj[1]) {
    case 0:
        if (D_80098A72[0] != 0) {
            Title_draw_backdrop();
            Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
            break;
        }
        func_80017C30(1);
        obj[1]++;
        /* fall through */
    case 1:
        Moji_work_stop_all();
        *(u16 *)(obj + 4) = 0x384; /* PS1-layout */
        obj[1]++;
        break;
    case 2:
        D_800C0C2A[0] = 0;
        D_800C0C26[0] = 0;
        func_800665FC(0);
        func_800137D4();
        func_80013F60(obj);
        break;
    case 3:
        obj[1] = obj[1] + func_800665FC(0);
        func_800137D4();
        break;
    case 4:
        if (D_800C1B92[0] == 1) {
            func_80017C30(0x16);
            func_80062368();
            func_80012F78(func_800155A4);
        } else {
            func_80017C30(9);
            func_800137D4();
            obj[0] = 4;
            obj[1] = 0;
        }
        break;
    }
    func_80062368();
}

extern s32 D_80098A58[]; /* the debug/option flag word (bit 0x40000000 ends the wait of step 2) */
extern u32 D_8008CB64[]; /* the text handed to func_8005382C */

/* The object of a message screen: step 0 waits for the fade D_80098A72 to be 0 (the fade step and the cursor of Title_menu_tabs_draw run while it is not), then closes the message windows and starts
 * the text D_8008CB64 in slot 0 (entry -1) with the hold timer (u16 at +4) at 0x384; step 2 ends the screen (step 0, object kind 4) when D_80098A58 bit 0x40000000 or a button bit 8 is set,
 * with the sound 0x83 on the button. The step is the byte at +1. */
void func_80013E0C(u8 *obj) {
    switch ((s8)obj[1]) { /* PS1-layout: the step at +1 */
    case 0:
        if (D_80098A72[0] != 0) {
            Title_draw_backdrop();
            Title_menu_tabs_draw((s8)obj[0xC]); /* PS1-layout */
            break;
        }
        func_80017C30(1);
        obj[1]++; /* PS1-layout */
        /* fall through */
    case 1:
        Moji_work_stop_all();
        func_8005382C(0, D_8008CB64[0], -1);
        *(u16 *)(obj + 4) = 0x384; /* PS1-layout */
        obj[1]++; /* PS1-layout */
        func_800137D4();
        break;
    case 2:
        if ((D_80098A58[0] & 0x40000000) || (D_800C0C2A[0] & 8)) {
            if (D_800C0C2A[0] & 8) {
                func_8001A008(0x83, 1, 0);
            }
            func_80017C30(9);
            obj[0] = 4; /* PS1-layout */
            obj[1] = 0; /* PS1-layout */
        }
        func_800137D4();
        break;
    }
    func_80062368();
}

/* Once the fade-in countdown D_80098A72 is 0: on to the next step of the object (the step is the byte at +1). */
void func_80013F60(u8 *obj) {
    if (D_80098A72[0] == 0) {
        obj[1]++;
    }
}

/* Once the fade-in countdown D_80098A72 is 0: back to step 0 of the next kind (the kind is the byte at +0, the step the byte at +1). */
void func_80013F8C(u8 *obj) {
    if (D_80098A72[0] == 0) {
        obj[1] = 0;
        obj[0]++;
    }
}
