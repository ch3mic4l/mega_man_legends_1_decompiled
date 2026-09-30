#include "common.h"

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    u16 unkC;
} LogoCmd;

extern volatile s32 D_80059BC0;
extern u8 D_80059BD0[4];
extern s32 D_80059C04;
extern LogoCmd *D_80059C08;
extern u8 D_8005B348[];

s32 CdControl(u8 cmd, u8 *param, u8 *result);
s32 CdControlB(u8 cmd, u8 *param, u8 *result);
s32 CdSync(s32 mode, u8 *result);

#define NULL ((void *)0)
#define SCRATCHPAD(off) (0x1F800000 + (off))
/* two banks of 0x25800 bytes (a 320x240 16bpp frame each), loaded in 20 strips of 0x1E00 */
#define LOGO_FRAME_BUF 0x80140000
/* two run-length buffers of 0x10000 bytes (bitstream for DecDCTvlc, input of DecDCTin), alternating */
#define LOGO_MDEC_BUF 0x80120000
/* four banks of 0x8000 bytes: the sectors of one frame are gathered here */
#define LOGO_STRIP_BUF 0x80100000
/* one CD sector (2048 bytes) is read here: a 32-byte header, then 2016 bytes of data */
#define LOGO_SECTOR_BUF 0x800F0000

typedef void (*CdlCB)(u8 intr, u8 *result);

CdlCB CdSyncCallback(CdlCB func);
CdlCB CdReadyCallback(CdlCB func);

extern volatile u8 D_80059BC8;
extern u8 D_80059BD4;
extern u8 D_80059BDC;

extern u8 D_80059BCB;
extern u8 D_80059C40[8];
extern s32 D_80059BB4;
extern s32 D_80059BD8;
extern s32 *D_80059C38;

void func_800118CC(u8 intr, u8 *result);
void func_80011C1C(u8 cmd, u8 *param, u8 *result);
void func_80011C84(u8 cmd, u8 *param, u8 *result);

extern s32 D_80059C20;
extern s32 D_80059C24;

typedef struct {
    u8 val0;
    u8 val1;
    u8 val2;
    u8 val3;
} CdlATV;

void CdMix(CdlATV *vol);

typedef struct {
    u8 pad0[0xA];
    u16 unkA;
    u8 padC[0x1E];
    u8 unk2A;
    u8 unk2B;
    u8 unk2C;
    u8 unk2D;
    u8 unk2E;
    u8 unk2F;
    u8 pad30[0x40];
    u32 unk70[8];
} LogoBuf;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} LogoRect;

void ClearOTag(u32 *ot, s32 n);
void func_80010AC4(LogoBuf *buf);

extern LogoBuf *D_80059BCC;
extern LogoBuf D_8005B5A8[2];

typedef struct {
    u8 unk0;
    u8 unk1;
    u16 unk2;
    u32 unk4;
    u8 pad8[0x1C];
    u8 unk24;
    u8 unk25;
    u16 unk26;
    union {
        u32 word;
        u16 half[2];
    } unk28;
    u16 unk2C;
    u8 pad2E[2];
    u32 unk30;
    union {
        s32 word;
        u8 byte[4];
    } unk34;
} LogoPad;

/* the pad buffers are also copied as plain bytes (align 1, so the copy is an unaligned block move) */
typedef struct {
    u8 b[0x38];
} LogoPadRaw;

typedef union {
    LogoPad pad;
    LogoPadRaw raw;
} LogoPadBuf;

extern LogoPadBuf D_8005B570;
extern LogoPadBuf D_8005B6C8;
extern LogoRect D_80059B1C;
extern s32 D_80059BBC;

void ResetCallback(void);
void SsInit(void);
void ResetGraph(s32 mode);
void DecDCTReset(s32 mode);
void SetVideoMode(s32 mode);
void InitPAD(void *buf0, s32 len0, void *buf1, s32 len1);
void StartPAD(void);
void ChangeClearPAD(s32 mode);
void ClearImage(LogoRect *rect, u8 r, u8 g, u8 b);
void VSyncCallback(s32 (*func)(void));
void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode);
void SsSetSerialVol(s32 s_num, s32 l_vol, s32 r_vol);
void func_80011004(void);
void func_800109F8(s32 idx);
s32 func_80010C18(void);
void __main(void);
void VSync(s32 mode);
void SetDispMask(s32 mask);
void PutDispEnv(void *env);
void PutDrawEnv(void *env);
void DrawOTag(u32 *ot);
s32 DrawSync(s32 mode);
void func_800108EC(void);
void func_80010BE0(void);
void func_80011680(void);
void func_80011730(void);
void func_80011DA8(void);
void func_800125E8(void);

void func_800107E8(void) {
    __main();
    func_800108EC();
    VSync(0);
    SetDispMask(1);
    func_80011DA8();
    while (1) {
        while ((u32)D_80059BC0 < *(u8 *)SCRATCHPAD(1)) {
        }
        D_80059BC0 = 0;
        PutDispEnv(D_80059BCC);
        PutDrawEnv((u8 *)D_80059BCC + 0x14);
        func_80011680();
        DrawOTag(D_80059BCC->unk70);
        func_80010BE0();
        *(u8 *)SCRATCHPAD(0) ^= 1;
        D_80059BCC = &D_8005B5A8[*(u8 *)SCRATCHPAD(0)];
        ClearOTag(D_80059BCC->unk70, 8);
        func_800125E8();
        func_80011730();
        DrawSync(0);
    }
}


void func_800108EC(void) {
    ResetCallback();
    func_80011004();
    SsInit();
    VSync(0);
    ResetGraph(0);
    DecDCTReset(0);
    SetVideoMode(0);
    InitPAD(&D_8005B570.pad, 8, &D_8005B6C8.pad, 8);
    D_8005B570.pad.unk34.word = 0x4001;
    D_8005B6C8.pad.unk34.word = 0x4001;
    StartPAD();
    ChangeClearPAD(0);
    ClearImage(&D_80059B1C, 0, 0, 0);
    func_800109F8(1);
    D_80059BCC = D_8005B5A8;
    *(u8 *)SCRATCHPAD(0) = 0;
    *(u8 *)SCRATCHPAD(1) = 2;
    VSyncCallback(func_80010C18);
    D_80059BBC = 0;
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
}

extern s16 D_8001D3D8[];
void SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h);
void SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h);

void func_800109F8(s32 idx) {
    LogoBuf *disp0;
    LogoBuf *disp1;

    SetDefDrawEnv((u8 *)&D_8005B5A8[0] + 0x14, 0, 0, D_8001D3D8[idx], 0xF0);
    disp0 = &D_8005B5A8[0];
    SetDefDispEnv(disp0, 0, 0x100, D_8001D3D8[idx], 0xF0);
    SetDefDrawEnv((u8 *)&D_8005B5A8[1] + 0x14, 0, 0x100, D_8001D3D8[idx], 0xF0);
    disp1 = &D_8005B5A8[1];
    SetDefDispEnv(disp1, 0, 0, D_8001D3D8[idx], 0xF0);
    func_80010AC4(disp0);
    func_80010AC4(disp1);
}

void func_80010AC4(LogoBuf *buf) {
    ClearOTag(buf->unk70, 8);
    buf->unkA = 0;
    buf->unk2A = 0;
    buf->unk2B = 0;
    buf->unk2C = 1;
    buf->unk2D = 0;
    buf->unk2E = 0;
    buf->unk2F = 0;
}

void func_80010B14(LogoPad *p) {
    if (p->unk0 == 0xFF) {
        p->unk24 = 0xFF;
        p->unk25 = 0;
        p->unk26 = 0;
        p->unk30 = 0;
        p->unk28.word = 0;
        return;
    }
    p->unk24 = p->unk1 >> 4;
    p->unk28.half[0] = p->unk26;
    p->unk30 = p->unk4;
    p->unk26 = ~p->unk2;
    p->unk28.half[1] = p->unk26 & ~p->unk28.half[0];
    p->unk2C = p->unk28.half[0] & ~p->unk26;
    if ((p->unk25 & 3) == 1) {
        p->unk34.byte[2] = 1;
    }
    if ((p->unk25 & 3) == 2) {
        p->unk34.byte[2] = 0;
    }
    {
        u32 t = (p->unk25 & 1) << 1;

        p->unk25 = (p->unk25 & 0xFD) | t;
    }
}

void func_80010BE0(void) {
    func_80010B14(&D_8005B570.pad);
    func_80010B14(&D_8005B6C8.pad);
}

s32 func_80010C18(void) {
    D_80059BC0 += 1;
    return D_80059BC0;
}

void func_80010C40(void) {
    u8 env[0x14];
    LogoPadRaw a;
    LogoPadRaw b;
    s32 x;
    s32 y;

    a = D_8005B570.raw;
    b = D_8005B6C8.raw;
    y = 0;
    x = 0;
    while (1) {
        func_80010BE0();
        if (D_8005B6C8.pad.unk26 & 0x10) {
            y -= 8;
        }
        if (D_8005B6C8.pad.unk26 & 0x40) {
            y += 8;
        }
        if (D_8005B6C8.pad.unk26 & 0x20) {
            x += 8;
        }
        if (D_8005B6C8.pad.unk26 & 0x80) {
            x -= 8;
        }
        if (D_8005B6C8.pad.unk28.half[1] & 8) {
            break;
        }
        if (D_8005B6C8.pad.unk28.half[1] & 0x200) {
            break;
        }
        SetDefDispEnv(env, x, y, 0x140, 0xF0);
        VSync(0);
        PutDispEnv(env);
    }
    D_8005B570.raw = a;
    D_8005B6C8.raw = b;
}

s32 CdInit(void);

extern u8 D_80059BC9;
extern u8 D_80059BCA;
extern s32 D_80059C00;
extern u8 D_80059C48;
extern u8 D_80059C74;

void func_80011004(void) {
    s32 i;

    while (CdInit() == 0) {
    }
    D_80059BCA = 0;
    D_80059C00 = 0;
    D_80059BC8 = 0;
    D_80059C74 = 7;
    D_80059BCB = 0;
    D_80059C48 = 0;
    D_80059BCA = 0;
    func_80011C84(0xE, &D_80059BCB, D_80059C40);
    D_80059BD4 = 1;
    for (i = 0xF0; i >= 0; i -= 0x10) {
        *(s32 *)(D_8005B348 + i) = 0;
    }
    D_80059C38 = (s32 *)D_8005B348;
    D_80059C08 = (LogoCmd *)D_8005B348;
    D_80059BB4 = 0;
    D_80059BD8 = 0;
    D_80059C24 = 0;
    D_80059C20 = 0;
    D_80059BC9 = 0;
}

void func_800110E4(void) {
}

INCLUDE_ASM("asm/us/logo/nonmatchings/main", func_800110EC);

void func_8001115C(void) {
    D_80059BD0[D_80059C04] = 0;
    D_80059C04 = (D_80059C04 + 1) & 3;
}

extern u32 D_80059BA0;
extern u8 *D_80059BB8;
extern volatile s32 D_80059C2C;
extern LogoRect D_8005AC30[];
extern s32 D_80059C3C;
extern s32 D_80059BB0;
extern s32 D_80059BA4;
extern u16 D_8005B59A;
s32 CdReset(s32 mode);
void func_80011614(void);
void func_80011860(void);
void func_80011830(u8 vol);
void func_80011940(s32 idx);
void func_80011CEC(u8 arg0);
void func_800117AC(void);
s32 func_800110EC(s32 *a, s32 **b);
void func_8001115C(void);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTvlc(s32 *in, u32 *out);
void DecDCTout(u8 *buf, s32 len);
void DecDCToutCallback(void (*func)(void));

void func_80011194(void) {
    LogoRect r;
    s32 sp18;
    s32 *sp1C;
    s32 i;
    u32 n;
    s32 ok;
    s32 ff;
    u32 lim;
    LogoRect *a;
    LogoRect *b;

    switch (D_80059C20) {
    case 0:
        if (D_80059BD4 == 0) {
            func_80011860();
        }
        r.w = 0x140;
        r.x = 0;
        r.y = 0;
        r.h = 0x1E0;
        D_80059C20 += 1;
        ClearImage(&r, 0, 0, 0);
        DrawSync(0);
        a = D_8005AC30;
        b = D_8005AC30 + 20;
        for (i = 0; i < 20; i++) {
            b->x = i * 16;
            a->x = i * 16;
            a->y = 0;
            b->y = 0x100;
            b->w = 0x10;
            a->w = 0x10;
            b->h = 0xF0;
            a->h = 0xF0;
            a++;
            b++;
        }
    case 1:
        if (D_80059BD4 != 0) {
            func_80011CEC(0xC8);
            D_80059C20 += 1;
    case 2:
            if (D_80059BB4 != 0) {
                D_80059BB4 -= 1;
                return;
            }
            D_80059BB4 = 0xFF;
            DecDCTReset(1);
            n = 0;
            i = 0;
            func_80011940(((LogoCmd *)D_80059C38)->unk4);
            D_80059BC9 = 3;
            D_80059BD8 = 1;
            D_80059C04 = 0;
            *(u8 *)SCRATCHPAD(1) = 1;
            D_80059BB0 = ((LogoCmd *)D_80059C38)->unk8;
            do {
                func_80011830(i & 0xFF);
                i++;
            } while (i < 0x7F);
            ff = 0xFF;
            do {
                ok = func_800110EC(&sp18, &sp1C);
                n++;
                if (ok != 0) {
                    goto found1;
                }
            } while (n <= 0x3FFFFF);
            goto fail;
found1:
            DecDCTvlc((s32 *)sp18, (u32 *)(LOGO_MDEC_BUF + (D_80059C3C << 16)));
            func_8001115C();
            D_80059C20 += 1;
    case 3:
            n = 0;
            lim = 0x3FFFFF;
            ff = 0xFF;
            do {
                ok = func_800110EC(&sp18, &sp1C);
                n++;
                if (ok != 0) {
                    goto found2;
                }
            } while (n <= lim);
fail:
            D_80059BDC |= 0x10;
            CdReadyCallback(NULL);
            CdReset(0);
            D_80059BCB = ff;
            D_80059C20 = 0;
            return;
found2:
            if ((((LogoCmd *)D_80059C38)->unkC & D_8005B59A) || sp1C[2] == D_80059BB0 ||
                (D_80059BDC | D_80059BA4) != 0) {
                D_80059C20 += 1;
            }
            D_80059C2C = 1;
            DecDCTReset(1);
            DecDCToutCallback(func_80011614);
            D_80059BA0 = 0;
            D_80059BB8 = (u8 *)(D_80059C3C * 0x25800 + LOGO_FRAME_BUF);
            DecDCTin((u32 *)(LOGO_MDEC_BUF + (D_80059C3C << 16)), 0);
            DecDCTout(D_80059BB8, 0x780);
            D_80059C3C ^= 1;
            DecDCTvlc((s32 *)sp18, (u32 *)(LOGO_MDEC_BUF + (D_80059C3C << 16)));
            func_8001115C();
            while (D_80059C2C != 0) {
            }
        }
        break;
    case 4:
        DecDCToutCallback(NULL);
        func_80011860();
        D_80059C20 += 1;
        break;
    case 5:
        D_80059BD8 = 0;
        func_800117AC();
        *(u8 *)SCRATCHPAD(1) = 2;
        break;
    }
}

void DecDCTout(u8 *buf, s32 len);


void func_80011614(void) {
    D_80059BA0 += 1;
    D_80059BB8 += 0x1E00;
    if (D_80059BA0 < 0x14) {
        DecDCTout(D_80059BB8, 0x780);
    } else {
        D_80059C2C = 0;
        DecDCToutCallback(0);
    }
}

void LoadImage(LogoRect *rect, u8 *p);

void func_80011680(void) {
    u32 src;
    s32 i;
    s32 one;
    LogoRect *rect;

    if (D_80059BD8 != 0) {
        i = 0;
        one = 1;
        rect = D_8005AC30 + *(u8 *)SCRATCHPAD(0) * 20;
        src = LOGO_FRAME_BUF;
        do {
            LoadImage(rect++, (u8 *)((one - D_80059C3C) * 0x25800 + src));
            i++;
            src += 0x1E00;
        } while (i < 20);
    }
}

extern void (*D_8001DF7C[])(void);

void func_80011730(void) {
    if (D_80059BDC != 0) {
        func_800117AC();
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    D_8001DF7C[*D_80059C38]();
}

void func_800117AC(void) {
    s32 *p = (s32 *)D_8005B348;

    if (*p != 0) {
        do {
            p[0] = p[4];
            p[1] = p[5];
            p[2] = p[6];
            p[3] = p[7];
            p += 4;
        } while (*p != 0);
    }
    p[4] = 0;
    D_80059C24 = 0;
    D_80059C20 = 0;
    D_80059C08 -= 1;
}

void func_80011830(u8 vol) {
    CdlATV atv;

    atv.val0 = vol;
    atv.val2 = vol;
    atv.val1 = 0;
    atv.val3 = 0;
    CdMix(&atv);
}

void func_80011860(void) {
    s32 i;

    i = 0x7F;
    do {
        func_80011830(i);
        i -= 1;
    } while (i > 0);
    D_80059BDC = 0;
    CdReadyCallback(0);
    CdSyncCallback(func_800118CC);
    func_80011C1C(9, NULL, D_80059C40);
}

void func_800118CC(u8 intr, u8 *result) {
    CdSyncCallback(0);
    if (intr == 2) {
        D_80059BD4 = 1;
        D_80059BC8 = 0;
        return;
    }
    D_80059BC8 = 0x80;
    D_80059BDC |= 8;
}

extern s32 D_80059B90;
extern u32 D_80059BA8;
extern s32 D_80059C58;

void func_80011A64(u8 intr, u8 *result);

INCLUDE_ASM("asm/us/logo/nonmatchings/main", func_80011940);

void CdGetSector(void *madr, s32 size);

void func_80011A64(u8 intr, u8 *result) {
    u32 *src;
    u32 *dst;
    u16 *hdr;
    s32 i;

    D_80059BB4 = 0x80;
    if (intr == 1) {
        CdGetSector((void *)LOGO_SECTOR_BUF, 0x200);
        hdr = (u16 *)LOGO_SECTOR_BUF;
        if (D_80059B90 != 0) {
            if (hdr[2] != 0) {
                return;
            }
            D_80059B90 = 0;
        }
        if (D_80059BD0[D_80059C58] != 0) {
            D_80059B90 = intr;
            return;
        }
        src = (u32 *)LOGO_SECTOR_BUF;
        dst = (u32 *)(D_80059BA8 + (hdr[2] << 5));
        for (i = 0; i < 8; i++) {
            *dst++ = *src++;
        }
        src = (u32 *)(LOGO_SECTOR_BUF + 0x20);
        dst = (u32 *)(D_80059BA8 + (hdr[3] << 5) + hdr[2] * 0x7E0);
        for (i = 0; i < 0x1F8; i++) {
            *dst++ = *src++;
        }
        if ((hdr[3] & 0xFFFF) == hdr[2] + 1) {
            D_80059BD0[D_80059C58] = 1;
            D_80059C58 = (D_80059C58 + 1) & 3;
            D_80059BA8 = LOGO_STRIP_BUF + (D_80059C58 << 15);
        }
    } else {
        D_80059BC8 = 0x80;
        D_80059BDC |= 4;
        CdReadyCallback(NULL);
    }
}

void func_80011C1C(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

void func_80011C84(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

void func_80011CEC(u8 arg0) {
    D_80059BB4 = 0;
    if (D_80059BCB != arg0) {
        if ((D_80059BCB & 0x80) != (arg0 & 0x80)) {
            D_80059BB4 = 2;
        }
        D_80059BCB = arg0;
        func_80011C84(0xE, &D_80059BCB, D_80059C40);
    }
}

void func_80011D5C(s32 arg0, s32 arg1, s16 arg2) {
    D_80059C08->unk0 = 5;
    D_80059C08->unk4 = arg0;
    D_80059C08->unk8 = arg1;
    D_80059C08->unkC = arg2;
    D_80059C08 += 1;
}

s32 func_80011D8C(void) {
    return D_80059C08 != (LogoCmd *)D_8005B348;
}

typedef struct {
    u32 addr : 24;
    u32 len : 8;
} P_TAG;

#define getaddr(p) ((u32)(((P_TAG *)(p))->addr))
#define setaddr(p, _addr) (((P_TAG *)(p))->addr = (u32)(_addr))
#define addPrim(ot, p) setaddr(p, getaddr(ot)), setaddr(ot, p)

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

extern u8 D_80059C50;
extern u8 D_80059C51;
extern u8 D_80059C54;
extern u8 D_80059C55;
extern LogoPoly D_80059C78[];
extern u8 D_8005A8F8[];

INCLUDE_ASM("asm/us/logo/nonmatchings/main", func_80011DA8);

void func_80011F88(u8 val) {
    LogoPoly *a;
    u8 *b;
    s32 i;
    s32 j;

    a = D_80059C78 + *(u8 *)SCRATCHPAD(0) * 80;
    b = D_8005A8F8 + *(u8 *)SCRATCHPAD(0) * 0x3C;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 16; j++) {
            a->b0 = val;
            a->g0 = val;
            a->r0 = val;
            addPrim((u32 *)D_80059BCC->unk70[0], a);
            a++;
        }
        addPrim((u32 *)D_80059BCC->unk70[0], b);
        b += 0xC;
    }
}

void func_80012094(void) {
    switch (D_80059C51) {
    case 0:
        D_80059C54 += 4;
        if (D_80059C54 >= 0x80) {
            D_80059C51 += 1;
            D_80059C54 = 0x80;
        }
        func_80011F88(D_80059C54);
        break;
    case 1:
        D_80059C55 += 1;
        if (D_80059C55 == 0x64) {
            u8 n = D_80059C51 + 1;
            D_80059C54 = 0x80;
            D_80059C55 = 0;
            D_80059C51 = n;
        }
        func_80011F88(0x80);
        break;
    case 2:
        D_80059C54 -= 4;
        if (D_80059C54 >= 0x80) {
            D_80059C51 = 0;
            D_80059C54 = 0;
            D_80059C50 += 1;
        }
        func_80011F88(D_80059C54);
        break;
    }
}


void func_800121D8(void) {
    s32 pad[2];

    switch (D_80059C51) {
    case 0:
        func_800109F8(0);
        D_80059C51 += 1;
        break;
    case 1:
        if (func_80011D8C() == 0) {
            D_80059C51 = 0;
            D_80059C50 += 1;
        }
        break;
    }
}

void func_80012264(void) {
    s32 pad[2];

    switch (D_80059C51) {
    case 0:
        func_800109F8(0);
        func_80011D5C(0xD0, 0x91, 0x2008);
        D_80059C51 += 1;
        break;
    case 1:
        if (func_80011D8C() == 0) {
            D_80059C51 = 0;
            D_80059C50 += 1;
        }
        break;
    }
}

typedef struct {
    P_TAG tag;
    u32 code[2];
} LogoDrMode;

extern u8 D_800461C4[];
extern char D_80059B24[];
extern LogoPoly D_8005A970[2];
extern LogoDrMode D_80059B40[2];
extern LogoDrMode D_80059B4C;

void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, LogoRect *tw);
void SendPAD(void);
void StopPAD(void);
void _96_init(void);
void LoadExec(char *path, u32 stack, u32 argc);

void func_80012300(void) {
    LogoRect rect;
    u8 *img;
    s32 idx;

    switch (D_80059C51) {
    case 0:
        func_800109F8(0);
        img = D_800461C4;
        rect.x = 0;
        rect.y = 0xF1;
        rect.w = 0x10;
        rect.h = 1;
        LoadImage(&rect, img + 0x14);
        rect.x = 0x280;
        rect.y = 0x100;
        rect.w = 0x24;
        rect.h = 0x20;
        LoadImage(&rect, img + 0x40);
        D_8005A970[0].tag.len = 4;
        D_8005A970[0].code = 0x64;
        D_8005A970[1].tag.len = 4;
        D_8005A970[1].code = 0x64;
        D_8005A970[1].r0 = 0x80;
        D_8005A970[0].r0 = 0x80;
        D_8005A970[1].g0 = 0x80;
        D_8005A970[0].g0 = 0x80;
        D_8005A970[1].b0 = 0x80;
        D_8005A970[0].b0 = 0x80;
        D_8005A970[1].x0 = 0xA0;
        D_8005A970[0].x0 = 0xA0;
        D_8005A970[1].y0 = 0xC8;
        D_8005A970[0].y0 = 0xC8;
        D_8005A970[1].w = 0x90;
        D_8005A970[0].w = 0x90;
        D_8005A970[1].h = 0x20;
        D_8005A970[0].h = 0x20;
        D_8005A970[1].clut = 0x3C40;
        D_8005A970[0].clut = 0x3C40;
        D_8005A970[1].u0 = 0;
        D_8005A970[0].u0 = 0;
        D_8005A970[1].v0 = 0;
        D_8005A970[0].v0 = 0;
        SetDrawMode(&D_80059B40[0], 0, 0, 0x1A, NULL);
        SetDrawMode(&D_80059B4C, 0, 0, 0x1A, NULL);
        D_80059C51 += 1;
        break;
    case 1:
        D_80059C51 += 1;
        break;
    case 2:
        DrawSync(0);
        SendPAD();
        StopPAD();
        _96_init();
        LoadExec(D_80059B24, 0x801FFF00, 0);
        break;
    }
    idx = *(u8 *)SCRATCHPAD(0);
    addPrim(D_80059BCC->unk70, &D_8005A970[idx]);
    addPrim(D_80059BCC->unk70, &D_80059B40[idx]);
}

extern void (*D_8001DF94[])(void);
void func_800125E8(void) {
    D_8001DF94[D_80059C50]();
}
