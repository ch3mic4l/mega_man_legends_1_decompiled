typedef union {
    unsigned char b[16];
    long w[4];
} COUNTTBL;

typedef struct {
    unsigned char flag0;
    unsigned char pad1;
    unsigned char subtype;
    unsigned char pad3[265];
} EM_ENTRY;

static COUNTTBL D_8009856c;

extern EM_ENTRY D_800bfb20[];
extern signed char D_800b5320;
extern signed char D_800b56d8;
extern signed char D_800b56a7[][8];
extern unsigned char D_800899e0[][16];

int func_80037440(void) {
    int i;
    int state;
    int v;
    int level;
    unsigned char threshold;
    unsigned char count;

    D_8009856c.w[0] = 0;
    D_8009856c.w[1] = 0;
    D_8009856c.w[2] = 0;
    D_8009856c.w[3] = 0;

    state = D_800b5320;

    for (i = 0; i < 16; i++) {
        if (D_800bfb20[i].flag0 & 1) {
            v = D_800bfb20[i].subtype - 128;
            if (v < 16) {
                D_8009856c.b[v]++;
            }
        }
    }

    level = (state == 6) ? D_800b56d8 : D_800b56a7[state][0];
    if (level >= 4) {
        level = 3;
    }

    threshold = D_800899e0[level][state];
    count = D_8009856c.b[state];
    return threshold > count;
}
