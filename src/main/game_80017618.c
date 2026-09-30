#include "common.h"
#include "psyq/libcd.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017618);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017668);

void func_80017684(s32 *src, s32 *dst, s32 count) {
    do {
        *dst++ = *src++;
    } while (--count != 0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800176A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800176DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017734);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177CC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017820);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001782C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017860);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001786C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800178FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017944);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017994);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800179FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017B24);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017C30);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017E94);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017ED0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018050);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800180D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800181D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800182D4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001840C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018534);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018850);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018BB8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019210);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800194C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800196A0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019760);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800198C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019918);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001997C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800199A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800199F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019A34);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019A70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019AA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019AE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019B14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019C20);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019D18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019DE0);

extern s32 D_800821F8[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 *D_800AD15C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80019F94(s32 arg0) {
    D_800AD15C[0] = &D_800821F8[arg0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019FB4);

extern u8 *D_80098938;
extern u8 D_800BE6D8[];

void func_8001A008(s16 arg0, s32 arg1, s32 arg2) {
    u8 *p = D_80098938;
    u8 *q;

    if (p == D_800BE6D8) {
        return;
    }
    p[0] = 0;
    q = D_80098938;
    *(s16 *)(q + 2) = arg0;
    *(s32 *)(q + 4) = arg1;
    *(s32 *)(q + 8) = arg2;
    q += 0x14;
    D_80098938 = q;
}

void func_8001A050(s16 arg0, s32 *arg1) {
    u8 *p = D_80098938;
    u8 *q;

    if (p == D_800BE6D8) {
        return;
    }
    p[0] = 1;
    q = D_80098938;
    *(s16 *)(q + 2) = arg0;
    *(s32 *)(q + 4) = arg1[0];
    *(s32 *)(q + 8) = arg1[1];
    q += 0x14;
    D_80098938 = q;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A0A8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A110);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A1FC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A238);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A274);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A63C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A6DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A744);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A834);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A968);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AA8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AC58);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AE6C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AEF0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B2F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B314);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B33C);

extern u16 D_800AD142[];
extern u8 D_800988DC;
extern s32 D_80098998;
extern volatile u8 D_800988C0;
extern u8 D_80098B42;
extern u8 D_800988EC;
extern u8 D_80098AA0;
extern u8 D_80098964;
extern u8 D_800A3A40[];
extern u8 *D_80098A84;
extern u8 *D_800989A4;
extern s32 D_80098828;
extern s32 D_80098968;
extern s32 D_800989C8;
extern s32 D_800989C4;
extern u8 D_800988D0;
extern u8 D_8009896C;
extern u8 D_80098A98;
extern u8 D_80098AB8[];
extern s32 D_80082CD0[];

void func_8001CAAC(void);
void func_8001CB7C(void);
void func_8001CC08(u8 intr, u8 *result);
void func_8001CC7C(s32 arg0, u8 *arg1);
void func_8001D254(u8 cmd, u8 *param, u8 *result);
void func_8001D2BC(u8 cmd, u8 *param, u8 *result);
void func_8001D324(u8 arg0);
void func_8001D394(u8 arg0);

void func_8001B3E4(void) {
    s32 i;

    while (CdInit() == 0) {
    }
    D_800988DC = 0;
    D_80098998 = 0;
    D_800988C0 = 0;
    D_80098B42 = 7;
    D_800988EC = 0;
    D_80098AA0 = 0;
    D_800988DC = 0;
    func_8001D2BC(0xE, &D_800988EC, &D_80098A98);
    D_80098964 = 1;
    for (i = 0xF0; i >= 0; i -= 0x10) {
        *(s32 *)(D_800A3A40 + i) = 0;
    }
    D_80098A84 = D_800A3A40;
    D_800989A4 = D_800A3A40;
    D_80098828 = 0;
    D_80098968 = 0;
    D_800989C8 = 0;
    D_800989C4 = 0;
    D_800988D0 = 0;
}

void func_8001B4C4(void) {
}



void func_8001B4CC(void) {
    s32 state = D_800989C4;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (D_80098964 == 0) {
        func_8001CB7C();
    }
    D_800989C4 += 1;
c1:
    if (D_80098964 == 0) {
        return;
    }
    func_8001D324(0xA0);
    D_800989C4 += 1;
c2:
    if (D_80098828 != 0) {
        D_80098828 -= 1;
        return;
    }
    func_8001CC7C(*(s32 *)(D_80098A84 + 4), (u8 *)*(s32 *)(D_80098A84 + 8));
    D_800988D0 = 0;
    D_80098828 = 0;
    D_800989C4 += 1;
c3:
    D_80098828 += 1;
    if (D_80098828 == 0x96) {
        D_8009896C |= 2;
    } else if (D_800988C0 == 0) {
        func_8001CAAC();
    }
}

void func_8001B63C(void) {
}

void func_8001B644(void) {
    s32 i;

    switch (D_800989C4) {
    case 0:
        i = 0x7F;
        do {
            func_8001D394(i);
            i--;
        } while (i > 0);
        D_800AD142[0] |= 0x8000;
        func_8001CB7C();
        D_800988D0 = 1;
        D_800989C4 += 1;
    case 1:
        if (D_80098964 != 0) {
            D_80098B42 = 1;
            func_8001CAAC();
        }
    }
}

void func_8001B6FC(void) {
    s32 i;

    switch (D_800989C4) {
    case 0:
        i = 0x7F;
        do {
            func_8001D394(i);
            i--;
        } while (i > 0);
        D_800AD142[0] |= 0x8000;
        func_8001CB7C();
        D_800988D0 = 1;
        D_800989C4 += 1;
    case 1:
        if (D_80098964 != 0) {
            D_80098B42 = 2;
            func_8001CAAC();
        }
    }
}

extern u16 D_800AD146;
extern u16 D_80098994;

void func_8001B7B4(void) {
    s32 i = 0x7F;

    do {
        func_8001D394(i);
        i--;
    } while (i > 0);
    D_800AD142[0] |= 0x8000;
    if (D_800988DC != 0) {
        D_800988DC = 0;
        D_800AD146 = D_80098994;
    } else {
        u16 tmp = D_800AD146;

        D_800AD146 = 0;
        D_800988DC = 1;
        D_80098994 = tmp;
    }
    func_8001CAAC();
}

extern void (*D_80087670[])(void);

void func_8001B858(void) {
    D_80087670[*(s32 *)(D_80098A84 + 8)]();
}


INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B89C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001BB4C);


void func_8001C7F0(void) {
    D_800989C4 += 1;
    CdSyncCallback(NULL);
}


void func_8001C824(void) {
    u8 pos[8];
    s32 state = D_800989C4;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (D_80098964 == 0) {
        func_8001CB7C();
    }
    D_800989C4 += 1;
c1:
    if (D_80098964 == 0) {
        return;
    }
    D_800988D0 = 0;
    CdSyncCallback((CdlCB)func_8001C7F0);
    CdIntToPos(*(s32 *)(D_80098A84 + 8), pos);
    func_8001D254(0x16, pos, &D_80098A98);
    D_80098828 = 0;
    D_800989C4 += 1;
c2:
    D_80098828 += 1;
    if (D_80098828 == 0x96) {
        D_8009896C |= 2;
    }
    return;
c3:
    func_8001CAAC();
}



INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001C95C);


void func_8001CAAC(void) {
    s32 *p = (s32 *)D_800A3A40;
    u8 *tail;

    while (p[0] != 0) {
        p[0] = p[4];
        p[1] = p[5];
        p[2] = p[6];
        p[3] = p[7];
        p += 4;
    }
    tail = D_800989A4;
    p[0] = 0;
    D_800989C8 = 0;
    D_800989C4 = 0;
    D_800989A4 = tail - 0x10;
}




void func_8001CB30(void) {
    D_8009896C = 0;
    CdReadyCallback(NULL);
    CdSyncCallback(func_8001CC08);
    func_8001D254(9, NULL, &D_80098A98);
}


void func_8001CB7C(void) {
    s32 i = 0x7F;

    do {
        func_8001D394(i);
        i--;
    } while (i > 0);
    D_8009896C = 0;
    D_800AD142[0] |= 0x8000;
    CdReadyCallback(NULL);
    CdSyncCallback(func_8001CC08);
    func_8001D254(9, NULL, &D_80098A98);
    D_800988D0 = 0;
    D_80098AB8[0] = 0;
}


void func_8001CC08(u8 intr, u8 *result) {
    CdSyncCallback(NULL);
    if (intr == 2) {
        D_80098964 = 1;
        D_800988C0 = 0;
    } else {
        D_800988C0 = 0x80;
        D_8009896C |= 8;
    }
}

extern s32 D_80098A7C;
extern s32 D_8009881C;
extern u8 *D_800987A4;


INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CC7C);

extern u8 D_800B5DB0[];
extern s32 D_80082CD8[];

void func_8001CD60(u8 intr, u8 *result) {
    s32 pos;
    s32 n;
    u8 *src;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        CdGetSector(D_800B5DB0, 3);
        pos = CdPosToInt(D_800B5DB0);
        if (pos != D_80098A7C) {
            flags = D_8009896C | 0x40;
            goto fail;
        }
        D_80098A7C = pos + 1;
        if (D_8009881C >= 0x800) {
            CdGetSector(D_800987A4, 0x200);
            if (D_800989C8 == 0) {
                if (D_80082CD8[*(s32 *)(D_80098A84 + 4) * 3] != *(s32 *)D_800987A4) {
                    flags = D_8009896C | 0x20;
                    goto fail;
                }
                D_800989C8 = intr;
            }
            D_8009881C -= 0x800;
            if (D_8009881C == 0) {
                CdReadyCallback(NULL);
                CdSyncCallback(func_8001CC08);
                func_8001D254(9, NULL, &D_80098A98);
            } else {
                D_800987A4 += 0x800;
            }
        } else {
            CdGetSector(D_800B5DB0, 0x200);
            src = D_800B5DB0;
            for (n = D_8009881C; n != 0; n--) {
                *D_800987A4 = *src++;
                D_800987A4 += 1;
            }
            CdSyncCallback(func_8001CC08);
            func_8001D254(9, NULL, &D_80098A98);
            goto ready;
        }
    } else {
        flags = D_8009896C | 4;
    fail:
        D_8009896C = flags;
        D_800988C0 = 0x80;
    ready:
        CdReadyCallback(NULL);
    }
}



INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CF98);

extern u8 D_80098B38[];

void func_8001D078(u8 intr, u8 *result) {
    s32 pos;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        if (D_80098B38[D_80098998] == 0) {
            CdGetSector(D_800B5DB0 + D_80098998 * 0x800, 3);
            pos = CdPosToInt(D_800B5DB0 + D_80098998 * 0x800);
            if (pos != D_80098A7C) {
                flags = D_8009896C | 0x40;
                goto fail;
            }
            D_80098A7C = pos + 1;
            CdGetSector(D_800B5DB0 + D_80098998 * 0x800, 0x200);
            D_80098B38[D_80098998] = 1;
            D_80098998 += 1;
            if (D_80098998 == 10) {
                D_80098998 = 0;
            }
            D_8009881C -= 0x800;
            if (D_8009881C <= 0) {
                CdReadyCallback(NULL);
                func_8001D254(9, NULL, &D_80098A98);
                CdSyncCallback(func_8001CC08);
            }
        } else {
            D_800988C0 = 0x80;
            D_8009896C |= 1;
            goto done;
        }
    } else {
        flags = D_8009896C | 4;
    fail:
        D_8009896C = flags;
        D_800988C0 = 0x80;
    done:
        CdReadyCallback(NULL);
        CdSyncCallback(func_8001CC08);
        func_8001D254(9, NULL, &D_80098A98);
    }
}

void func_8001D254(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

void func_8001D2BC(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

void func_8001D324(u8 arg0) {
    D_80098828 = 0;
    if (D_800988EC != arg0) {
        if ((D_800988EC & 0x80) != (arg0 & 0x80)) {
            D_80098828 = 2;
        }
        D_800988EC = arg0;
        func_8001D2BC(0xE, &D_800988EC, &D_80098A98);
    }
}

extern u8 D_800AD140[];
extern u8 D_800AD154;
extern u8 D_800AD155;
extern u8 D_800AD156;
extern u8 D_800AD157;

void func_8001D394(u8 arg0) {
    u8 *base = D_800AD140;

    if (D_800AD142[0] & 1) {
        D_800AD154 = arg0;
        D_800AD155 = arg0;
        D_800AD156 = arg0;
        D_800AD157 = arg0;
    } else {
        D_800AD154 = arg0;
        D_800AD155 = 0;
        D_800AD156 = arg0;
        D_800AD157 = 0;
    }
    CdMix((CdlATV *)(base + 0x14));
}

void func_8001D414(s32 arg0, s32 arg1) {
    s32 *p = (s32 *)D_800989A4;

    p[0] = 4;
    p[1] = arg0;
    p[2] = arg1;
    D_800989A4 = (u8 *)(p + 4);
}

void func_8001D440(s32 arg0) {
    s32 *p = (s32 *)D_800989A4;

    p[0] = 6;
    p[1] = arg0;
    D_800989A4 = (u8 *)(p + 4);
}

void func_8001D468(s32 arg0, s32 arg1) {
    s32 *p = (s32 *)D_800989A4;

    p[0] = 1;
    p[1] = arg0;
    p[2] = arg1;
    D_800989A4 = (u8 *)(p + 4);
}

extern s32 D_800A3A50[];

void func_8001D494(s32 arg0, s32 arg1, s32 arg2) {
    s32 *p;
    s32 *dst;
    s32 *end;
    s32 *tail;

    if (arg1 == 1) {
        for (p = D_800A3A50; p < (s32 *)D_800989A4; p += 4) {
            if (p[0] == 2 && p[2] == 1) {
                end = (s32 *)D_800989A4;
                for (dst = p; dst + 4 < end; dst += 4) {
                    dst[0] = dst[4];
                    dst[1] = dst[5];
                    dst[2] = dst[6];
                    dst[3] = dst[7];
                }
                D_800989A4 -= 0x10;
            }
        }
    }
    tail = (s32 *)D_800989A4;
    tail[0] = 2;
    tail[1] = arg0;
    tail[2] = arg1;
    tail[3] = arg2;
    D_800989A4 = (u8 *)(tail + 4);
}

extern u32 *D_80088F9C[];
extern u32 **D_80088EF8[];
extern u32 D_800989B8;
extern u32 D_800989BC;
extern u32 D_800989C0;

void func_8001D58C(u32 arg0) {
    u32 *node = (u32 *)D_800989A4;
    u32 sel = (arg0 >> 28) & 3;
    u32 idx = (arg0 << 4) >> 20;
    u32 flag = arg0 & 0x40000000;
    u32 *p;
    u32 a;
    u32 b;

    D_800989B8 = arg0;
    node[0] = 4;
    arg0 &= 0xFFFF;
    p = D_80088F9C[sel];
    node[1] = p[idx];
    p = D_80088EF8[sel][idx];
    node[2] = p[arg0 * 2];
    node[3] = p[arg0 * 2 + 1] | flag;
    a = *(u32 *)(D_80098A84 + 8);
    D_800989BC = a;
    b = *(u32 *)(D_80098A84 + 12);
    D_800989A4 = (u8 *)(node + 4);
    D_800989C0 = b;
}


void func_8001D6D8(s32 arg0);

void func_8001D648(u32 arg0) {
    u32 sel = arg0 >> 28;
    u32 *p = D_80088F9C[sel];
    u32 **recs = D_80088EF8[sel];
    u32 idx = (arg0 << 4) >> 20;
    u32 file;

    arg0 &= 0xFFFF;
    file = p[idx];
    p = recs[idx];
    func_8001D6D8(D_80082CD0[file * 3] + (p[arg0 * 2] & 0xFFFFFF));
}

void func_8001D6D8(s32 arg0) {
    s32 *p;
    s32 *dst;
    s32 *tail;
    s32 zero;

    for (p = D_800A3A50; p < (s32 *)D_800989A4; p += 4) {
        if (p[0] == 7) {
            for (dst = p; dst + 4 < (s32 *)D_800989A4; dst += 4) {
                zero = 0;
                dst[zero] = dst[4];
                dst[1] = dst[5];
                dst[2] = dst[6];
                dst[3] = dst[7];
            }
            D_800989A4 -= 0x10;
        }
    }
    tail = (s32 *)D_800989A4;
    tail[0] = 7;
    tail[2] = arg0;
    D_800989A4 = (u8 *)(tail + 4);
}

void func_8001D7AC(s32 arg0) {
    func_8001D6D8(D_80082CD0[arg0 * 3]);
}

void func_80012E98(s32 arg0);

void func_8001D7E4(void) {
    while (D_800989A4 != D_800A3A40) {
        func_80012E98(1);
    }
}

s32 func_8001D838(void) {
    return D_800989A4 != D_800A3A40;
}

extern u8 D_80098788;

void func_8001D854(u8 arg0) {
    if (D_80098788 == 0) {
        D_80098788 = arg0;
    }
}

extern u8 D_80098AB8[]; /* extent unknown; incomplete array preserves absolute addressing */
s32 func_8001D878(void) {
    return D_80098AB8[0] & 0x20;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001D888);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001D8C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001D928);

extern u8 D_800C1B63[]; /* inside Game_work (+0x53) */ /* extent unknown; incomplete array preserves absolute addressing */

void func_8001D974(void) {
    D_800C1B63[0] += 1;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001D990);

extern u8 D_800BE378[];
s32 func_8001DA58(u32 arg0) {
    u8 pad[8]; /* unused: only reproduces the original's 8-byte stack frame */
    s32 bit = arg0 & 7;
    s32 idx = arg0 >> 3;
    s32 mask = 0x80 >> bit;

    return (D_800BE378[idx] & mask) != 0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DA8C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DCD0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DD88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DDC0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DDE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DE84);

void func_8001DEDC(void) {
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DEE4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DF10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DFEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E068);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E20C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E390);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E3F0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E460);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E4C4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E550);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E6C0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E7E4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E810);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E83C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E968);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001EAE8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001EB98);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001EC0C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001F070);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001F158);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001F1DC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001F20C);
